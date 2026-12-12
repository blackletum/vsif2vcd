
#pragma once
#include "pch.hpp"
#include "CRC.h"
namespace BSPParser {
constexpr auto Map_MaxName = 32;
constexpr auto Map_MaxKey = 64;
constexpr auto Map_MaxValue = 1024;
	 struct Map_Scene {
                unsigned int CRC=-1;
        std::string Name;



        Map_Scene() {

        };
        Map_Scene(const char* name) {

            //strncpy(this->Name, name, Map_MaxName + 1);
            this->Name = name;
            Helper::ReplaceAll(this->Name,"\\","/");
            boost::algorithm::to_lower(this->Name);
            recalculateCRC(normalizeString());

        };
        Map_Scene(std::string name) : Map_Scene(name.c_str()) {} ;

        std::strong_ordering operator <=>(const BSPParser::Map_Scene& other) const;
        bool operator ==(const BSPParser::Map_Scene& other) const;

		

	 private:
        void recalculateCRC(std::string name) {
            CRC = CRC_Hash((unsigned char*)name.data(),name.size());
		}
        std::string normalizeString() {
            std::string name = Name;
            boost::algorithm::to_lower(name);
            std::replace(name.begin(),name.end(),'/','\\');
            return name;
            //Name = name.c_str();
           // strncpy(Name,name.c_str(),Map_MaxValue+1);

		}
    } ;
    extern std::set<Map_Scene> Scenes;







	int ExtractNames(std::string GameDirectory);

}

