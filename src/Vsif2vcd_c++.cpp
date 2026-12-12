    // Vsif2vcd_c++.cpp: definiuje punkt wejścia dla aplikacji.
    //
#include <filesystem>
#include <set>
#include <spdlog/spdlog.h>
#include <spdlog/sinks/stdout_sinks.h>
    #include "program.h"
#include "helper.hpp"
    #include "VSIF.hpp"
#include "BVCD.hpp"


#include <kvpp/kvpp.h>
    #include "response_system.h"

    #include "hardcoded_entries.h"


#include "fcaseopen.h"





    using namespace std;



    int main(int argc, char* argv[]){
        //TODO: PROFILE!
        int ExitCode;
        puts("VSIF2VCD version 3.0 (?????)");
        puts("By http://steamcommunity.com/id/SiPlus and github.com/MrSoup678");
        string gameDir;
        if (argc < 2)
        {
            puts("Input game directory:");
            getline(cin, gameDir);
        }
        else {
            gameDir = argv[1];
        }
        spdlog::set_pattern("[%L] %!: %v");

        auto console = spdlog::stdout_logger_mt("console");
        spdlog::set_default_logger(console);
        //puts("Initializing LZMA uncompression module");
        ExitCode = Program::doStart(gameDir);
        return ExitCode;
    }






    CGameInfo Program::gi;
    std::set<BSPParser::Map_Scene> BSPParser::Scenes;
    //VSIF::ValveScenesImageFile* Helper::vsif;
    std::shared_ptr<VSIF::CStringPool> Helper::VsifStringPool;



    //VSIF::ValveScenesImageFile* Helper::vsif;
    int Program::doStart(std::string gameDir) {

        using std::filesystem::path;
        using std::filesystem::canonical;
        path gameDirPath(gameDir);

        try {

          auto absGameDir = canonical(gameDirPath);
          if(!std::filesystem::is_directory(absGameDir))
            {
              SPDLOG_ERROR("Expected directory!");
              return 1;
            }
          SPDLOG_INFO("Full gameDirPath is {}", absGameDir.string());
        } catch (const std::exception& ex) {
          SPDLOG_CRITICAL("Unable to resolve path {0}: {1}",gameDir,ex.what());
          return 1;
        }

        //TODO: TF2 item schema
        //TODO: VCD filelist from public sdks
        try{
        gi = CGameInfo(gameDir);

        gi.initializeFileSystem();
        } catch (std::filesystem::filesystem_error &fserror) {
          SPDLOG_CRITICAL("Initialization failed. Check supplied game installation.");
          return 2;
        } catch (std::exception& ex) {
          SPDLOG_CRITICAL("Initalization failed: {0}",ex.what());
          return 3;
        }

        //BSPParser::Scenes.reserve(65536); //any more than that and we may run into CRC collisions.
        std::string tmpDir;
        gi.prepareTmpDirectory(tmpDir);
        std::variant<VSIF::ValveScenesImageFile,VSIF::ValveScenesImageFile_v3> vsif; //= VSIF::ValveScenesImageFile(tmpDir + "/scenes/scenes.image");
        bool error;
        if(!VSIF::ValveScenesImageFile::Open(tmpDir + "/scenes/scenes.image",vsif,error)){
          //We're likely not needed...
            if(!error){

                SPDLOG_INFO("Decompilation likely not needed! Check the directory at {0}",tmpDir);
              } else {
                SPDLOG_INFO("HINT: Decompilation may be not needed after all... check the directory at {} to check if that is the case.",tmpDir);
              }
          return 0;
        }
        {

            //Helper::vsif = &vsif;
            std::weak_ptr<VSIF::CStringPool> stringPool = std::visit([] (auto&& vsif){return vsif.stringPool->getWeakPtr();},vsif);
            //Helper::VsifStringPool = &vsif.stringPool;

            Helper::VsifStringPool = stringPool.lock();
        }
        //} catch (std::filesystem::filesystem_error &fserror) {

        //}
        loadSceneListFromDatabase();

        std::visit([] (auto&& vsif){vsif.fillWithVCDS();},vsif);



        SPDLOG_INFO("Now extracting scene names from maps.");
    //BSPParser and RRParser should be easy to run at the same time
        BSPParser::ExtractNames(tmpDir);
    //#if 0
        SPDLOG_INFO("Now extracting scene names from response system.");
        /*
         * TF2: why there are dupes?
         * crc 0X0000EB69 is dupe of scenes/Player/Scout/low/399.vcd wtf
         * there is 4000 dead scenes wtf.
         */
        RRParser::initRules(tmpDir);
        RRParser::dumpSceneNames();

        //TODO: Wait for the threads
        dumpSceneNamesFromItemsGame(tmpDir);
    //#endif
        appendHardCodedEntries();
#ifndef NDEBUG
        {
        std::ofstream outputFile("./dump_vcd.txt");
        for (auto scene: BSPParser::Scenes)
    {

        outputFile << scene.Name <<std::endl;
    }
    outputFile.flush();
    outputFile.close();
    }
#endif

        SPDLOG_INFO("Now decompiling...");
        int numOfVcds = std::visit([] (auto&& vsif){return vsif.vcds.size();},vsif);


        for (int i=0;i< numOfVcds;i++) {
            //VSIF::VSIF_Entry entry = vsif.entries[i];
            //std::string strDump = vsif.vcds[i].dumpText();
            VSIF::VSIF_Entry entry = std::visit([i] (auto&& vsif){return vsif.entries[i];},vsif);
            std::string strDump = std::visit([i] (auto&& vsif){return vsif.vcds[i].dumpText();},vsif);
            // now find the path this crc is refering to.
            auto strEntryIter = std::find_if(BSPParser::Scenes.begin(),BSPParser::Scenes.end(),[&entry](const BSPParser::Map_Scene& element){
                return entry.CRC==element.CRC;
            });
            std::string targetPathStr = tmpDir;
            if (strEntryIter!=BSPParser::Scenes.end()) {
                SPDLOG_INFO("CRC ({1:#08X}) hit! Path is {0}",strEntryIter->Name,entry.CRC);
                std::string targetFile = strEntryIter->Name;
                targetPathStr = tmpDir+targetFile;

                //Now check if this is already unpacked.
                FILE* fileTest;
                fileTest = fcaseopen(targetPathStr.c_str(),"r");
                if(fileTest)
                  {
                    SPDLOG_INFO("Path {0} already found! Skipping...",targetFile);
                    fclose(fileTest);
                    continue;
                }
            } else {
                SPDLOG_INFO("CRC ({0:#08X}) miss!",entry.CRC);
                std::string targetFile = "/_failed/"+std::to_string(entry.CRC)+".vcd";
                targetPathStr = tmpDir+targetFile;
            }

            std::filesystem::path targetPath(targetPathStr);
            auto targetDir = targetPath;
            targetDir = targetDir.remove_filename();
            std::filesystem::create_directories(targetDir);
            std::ofstream outputFile(targetPath);
            outputFile << strDump;
            outputFile.flush();
            outputFile.close();
        }

        SPDLOG_INFO("Done decompiling!");

       // Helper::VsifStringPool = nullptr;
       // Helper::vsif = nullptr;

        return 0;


    }

    void Program::appendHardCodedEntries()
    {
        std::vector<BSPParser::Map_Scene> hardcodedScenes;
        hardcodedScenes.reserve(hardcodedEntries.size());
        for (auto iter = hardcodedEntries.begin(); iter != hardcodedEntries.end(); ++iter) {
            hardcodedScenes.emplace_back((char*)iter->c_str());
        }
        SPDLOG_INFO("Appended {0} hardcoded entries.", hardcodedEntries.size());
        BSPParser::Scenes.insert(hardcodedScenes.begin(),hardcodedScenes.end());
    }

    void Program::loadSceneListFromDatabase()
        {
            std::ifstream fileDB("./scene_filelist.txt");
            for (std::string line;safeGetline(fileDB,line);) {
                BSPParser::Scenes.emplace(line.c_str());
            }
        };


        void Program::dumpSceneNamesFromItemsGame(std::string tmpDir)
            {
                std::ifstream itemsDB(tmpDir+"/scripts/items/items_game.txt");
                itemsDB.seekg(0, std::ios::end);
                size_t size = itemsDB.tellg();
                std::shared_ptr<std::string>  buffer = std::make_shared<std::string>(size,' ');
                itemsDB.seekg(0);
                itemsDB.read(&(*buffer)[0], size);
                std::unique_ptr<kvpp::KV1<std::string_view>> itemsGame = std::make_unique<kvpp::KV1<std::string_view>>(*buffer);
                //Check if we have taunt prefab. if not this is not TF2's items.
                if (!(*itemsGame)["items_game"]["prefabs"]["taunt"])
                {
                    SPDLOG_INFO("Item definition probably does not list vcds.");
                    return;
                }
                auto itemList=(*itemsGame)["items_game"]["items"];

                for (auto itemIter = itemList.begin();itemIter!=itemList.end();itemIter++)
                {
                    if (!(*itemIter)["taunt"])
                        continue;
                    auto tauntData = (*itemIter)["taunt"];
                    std::vector<std::string> vcds;
                    auto doFetchVCDs=[&vcds](kvpp::KV1ElementReadable<std::string_view> tauntData){
                        //depth at most 2
                        for(auto classTaunts:tauntData)
                        {
                            if( classTaunts.getChildCount()!=0)
                                {
                                    for (auto classTaunt:classTaunts)
                                        vcds.emplace_back(classTaunt.getValue<std::string_view>());
                                }
                                else {
                                    vcds.emplace_back(classTaunts.getValue<std::string_view>());
                                };
                        };
                    };

                    auto doFetchInputVCDs=[&vcds,doFetchVCDs](kvpp::KV1ElementReadable<std::string_view> tauntData){


                        for (auto inputButtons:tauntData) //at most 4, for attack1, attack2, forward and backward
                        {
                            for (auto inputKey:inputButtons){ // press and release
                                doFetchVCDs(inputKey);
                            }
                        }
                        /*
                        for(auto classTaunts:tauntData)
                        {
                            if( classTaunts.getChildCount()!=0)
                            {
                                for (auto classTaunt:classTaunts)
                                    vcds.emplace_back(classTaunt.getValue<std::string_view>());
                            }
                            else {
                                vcds.emplace_back(classTaunts.getValue<std::string_view>());
                            };
                        };
                        */
                    };

                    if(auto tauntVCDs = tauntData["custom_taunt_scene_per_class"];tauntVCDs)
                        doFetchVCDs(tauntVCDs);
                    if(auto tauntVCDs = tauntData["custom_partner_taunt_per_class"];tauntVCDs)
                        doFetchVCDs(tauntVCDs);
                    if(auto tauntVCDs = tauntData["custom_partner_taunt_initiator_per_class"];tauntVCDs)
                        doFetchVCDs(tauntVCDs);
                    if(auto tauntVCDs = tauntData["custom_partner_taunt_receiver_per_class"];tauntVCDs)
                        doFetchVCDs(tauntVCDs);
                    if(auto tauntVCDs = tauntData["custom_taunt_prop_scene_per_class"];tauntVCDs)
                        doFetchVCDs(tauntVCDs);
                    if(auto tauntVCDs = tauntData["custom_taunt_prop_outro_scene_per_class"];tauntVCDs)
                        doFetchVCDs(tauntVCDs);
                    if(auto tauntVCDs = tauntData["custom_taunt_input_remap"];tauntVCDs)
                        doFetchInputVCDs(tauntVCDs);
                    if(auto tauntVCDs = tauntData["custom_taunt_prop_input_remap"];tauntVCDs)
                        doFetchInputVCDs(tauntVCDs);

                    for (auto vcd:vcds)
                        {

                            auto result = BSPParser::Scenes.emplace(vcd);
                        }

                }

            };

