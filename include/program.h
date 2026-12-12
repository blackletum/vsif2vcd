#pragma once

#include "pch.hpp"
#include "map_bsp.hpp"
#include "gameinfo.hpp"
using namespace FileSystem;


namespace Program {

	int doStart(std::string gameDir);

	//gameinfo object
	extern CGameInfo gi;
    //extern VSIF::ValveScenesImageFile vsif;

    void loadSceneListFromDatabase();
        void appendHardCodedEntries();
        void dumpSceneNamesFromItemsGame(std::string tmpDir);
};




