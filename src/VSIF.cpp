#if defined(ENABLE_TESTING) && defined(TESTING_VSIF)

#define BOOST_TEST_MODULE "testVSIF"

#define BOOST_TEST_MAIN
//vcpkg provides only static libraries
#if 0
#if !defined( WIN32 )
#define BOOST_TEST_DYN_LINK
#endif
#endif
#include <boost/test/unit_test.hpp>
#endif


#include "VSIF.hpp"
#include "BVCD.hpp"




#if defined(ENABLE_TESTING) && defined(TESTING_VSIF)
BOOST_AUTO_TEST_CASE(testVSIF) {


	VSIF::ValveScenesImageFile vsif("D:/SteamLibrary/steamapps/common/Team Fortress 2/tmp/scenes/scenes.image");
	
}
#endif


#if !defined(ENABLE_TESTING)
void VSIF::ValveScenesImageFile::fillWithVCDS()
{

    vcds.reserve(header.ScenesCount);
    for (unsigned int i=0;i<header.ScenesCount;i++){
        VSIF::VSIF_Entry entry = entries[i];
        //[first,last) - we need [first,last] so effectively [first,last+sizeof(char))
        //TODO - can std::next return end iterator?
        uint32_t startPos = entry.Offset-dataPos;

        std::vector<std::byte> bvcd(std::next(sceneBuffer.begin(),startPos),
                                    std::next(sceneBuffer.begin(),startPos+entry.Size));


        BVCD::VCD vcdMem = BVCD::getSceneFromBuffer(bvcd);
        SPDLOG_INFO("Got VCD with CRC {0:#010X} from filebuffer size {1} B.", entry.CRC,entry.Size);
        //BVCD::VCD* vcdMemPtr = &vcdMem;
        vcds.push_back(vcdMem);

    }
}

void VSIF::ValveScenesImageFile_v3::fillWithVCDS()
{

    vcds.reserve(header.ScenesCount);
    for (unsigned int i=0;i<header.ScenesCount;i++){
        VSIF::VSIF_Entry entry = entries[i];
        //[first,last) - we need [first,last] so effectively [first,last+sizeof(char))
        //TODO - can std::next return end iterator?
        uint32_t startPos = entry.Offset-dataPos;

        std::vector<std::byte> bvcd(std::next(sceneBuffer.begin(),startPos),
                                    std::next(sceneBuffer.begin(),startPos+entry.Size));


        BVCD::VCD vcdMem = BVCD::getSceneFromBuffer(bvcd);
        SPDLOG_INFO("Got VCD with CRC {0:#010X} from filebuffer size {1} B.", entry.CRC,entry.Size);
        //BVCD::VCD* vcdMemPtr = &vcdMem;
        vcds.push_back(vcdMem);

    }
}
#endif


static bool is_empty(std::ifstream& pFile)
{
    return pFile.peek() == std::ifstream::traits_type::eof();
}


bool VSIF::ValveScenesImageFile::Open(std::string filePath,std::variant<VSIF::ValveScenesImageFile,VSIF::ValveScenesImageFile_v3>& out,bool& error)
{
    error = false;
    using Buffer = std::vector<char>;
    using OutputAdapter = bitsery::OutputBufferAdapter<Buffer>;
    using InputAdapter = bitsery::InputBufferAdapter<Buffer>;
    std::ifstream fileStream = std::ifstream(filePath, std::ios::in | std::ios::binary);

    if (!fileStream || is_empty(fileStream))
    {
        return false;
    }
fileStream.seekg(0, std::ios_base::end);
    auto size = fileStream.tellg();

    fileStream.seekg(0, std::ios_base::beg);

    Buffer fileBuf(std::istreambuf_iterator<char>(fileStream), {});
    /*
    fileBuf.reserve(size);
    fileStream.read(fileBuf.data(), size);
    assert(fileBuf.size() != 0);
    */
    SPDLOG_INFO("Loading file header of {0}", filePath);

    VSIF_Header header;

    bitsery::quickDeserialization<InputAdapter, VSIF_Header>(InputAdapter{ fileBuf.begin(),fileBuf.end() }, header);

    fileStream.seekg(0, std::ios_base::beg);
    if(header.Version<2){
        error=true;
        SPDLOG_ERROR("This utility supports versions 2 and 3 of VSIF file, got version {0}",header.Version);
        return false;
    } else if (header.Version ==2)
    {
        ValveScenesImageFile vsif;
        vsif.size = size;
        bitsery::quickDeserialization<InputAdapter, ValveScenesImageFile>(InputAdapter{ fileBuf.begin(),fileBuf.end() }, vsif);
        out = vsif;
    }else if (header.Version ==3)
    {
        ValveScenesImageFile_v3 vsif;

        vsif.size = size;
        bitsery::quickDeserialization<InputAdapter, ValveScenesImageFile_v3>(InputAdapter{ fileBuf.begin(),fileBuf.end() }, vsif);
        out = vsif;
    }

    int numOfEntries = std::visit([] (auto&& vsif){return vsif.entries.size();},out);



    SPDLOG_INFO("File header loaded. Found {0} scenes.",numOfEntries);
    return true;
}
