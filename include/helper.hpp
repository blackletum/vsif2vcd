#pragma once
#include "pch.hpp"
#include <concepts>


namespace VSIF {
    class ValveScenesImageFile;
    class CStringPool;
}

#pragma once
namespace Helper {
	static inline uint32_t FourCC(char ID[4]) {
		return (ID[0] | (ID[1] << 8) | (ID[2] << 16) | (ID[3] << 24));
	}

    //extern VSIF::ValveScenesImageFile* vsif;
    extern std::shared_ptr<VSIF::CStringPool> VsifStringPool;



    static inline void stripQuotes(std::string& quoted)
    {
        if (quoted[0] == '\"' && quoted[quoted.length()-1]=='\"') {
            quoted = quoted.substr(1,quoted.length()-2);
        }

    }

    //https://stackoverflow.com/a/53268928


    //FIXME:Constrain this somehow. Ideally via c++20's concepts.
    template <typename Cont, typename Pred>
    Cont filter(const Cont &container, Pred predicate) {
        Cont result;
        std::copy_if(container.begin(), container.end(), std::back_inserter(result), predicate);
        return result;
    }

    void ReplaceAll(std::string &str, const std::string& from, const std::string& to) ;

    std::istream& safeGetline(std::istream& is, std::string& t);
    static inline bool compareChar(char & c1, char & c2)
    {
        if (c1 == c2)
            return true;
        else if (std::toupper(c1) == std::toupper(c2))
            return true;
        return false;
    }
    /*
     * Case Insensitive String Comparision
     */
    static inline bool caseInSensStringCompare(std::string & str1, std::string &str2)
    {
        return ( (str1.size() == str2.size() ) &&
                 std::equal(str1.begin(), str1.end(), str2.begin(), &compareChar) );
    }


    std::string casepath_str(std::string orig);



};
