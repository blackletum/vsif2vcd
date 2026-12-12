#include "helper.hpp"




std::string Helper::casepath_str(std::string orig)
{
    using std::filesystem::path;
    using std::filesystem::directory_iterator;
    path origPath(orig);
    bool reachedLastKnown = false;
    directory_iterator endIter;
    directory_iterator dirIter;
    std::string outPath;
    if(origPath.is_absolute())
    {
        dirIter = directory_iterator{origPath.root_path()};
        outPath +=origPath.root_path();
    }
    else
    {

        dirIter = directory_iterator{"."};
        outPath +=".";
    }
    std::vector<path> origPathSegs(origPath.begin(),origPath.end());
    {
        //TODO: test this on relative paths.
        auto tmp = origPathSegs[0];
        auto _ = std::remove(origPathSegs.begin(),origPathSegs.end(),tmp);
    }
    origPathSegs.pop_back();

    for (path seg: origPathSegs){
        if (reachedLastKnown)
        {
            outPath += seg.filename();
            continue;
        }
        auto found = std::find_if(dirIter,endIter,[seg](auto dirEntry)-> bool {
            return boost::iequals(dirEntry.path().filename().generic_string(),seg.filename().generic_string());
                                  });
        if (found==endIter)
        {
            reachedLastKnown = true;
            outPath += seg.filename();
            continue;
        }

        outPath += found->path().filename();
        if (found->is_directory())
        {
            outPath += "/";
            dirIter = directory_iterator{found->path()};
        }
        continue;
    }
    return outPath;
}

void Helper::ReplaceAll(std::string &str, const std::string& from, const std::string& to) {
    size_t start_pos = 0;
    while((start_pos = str.find(from, start_pos)) != std::string::npos) {
        str.replace(start_pos, from.length(), to);
        start_pos += to.length(); // Handles case where 'to' is a substring of 'from'
    }
    //return str;
}

std::istream& Helper::safeGetline(std::istream& is, std::string& t)
{
    t.clear();

           // The characters in the stream are read one-by-one using a std::streambuf.
           // That is faster than reading them one-by-one using the std::istream.
           // Code that uses streambuf this way must be guarded by a sentry object.
           // The sentry object performs various tasks,
           // such as thread synchronization and updating the stream state.

    std::istream::sentry se(is, true);
    std::streambuf* sb = is.rdbuf();

    for(;;) {
        int c = sb->sbumpc();
        switch (c) {
        case '\n':
            return is;
        case '\r':
            if(sb->sgetc() == '\n')
                sb->sbumpc();
            return is;
        case std::streambuf::traits_type::eof():
            // Also handle the case when the last line has no line ending
            if(t.empty())
                is.setstate(std::ios::eofbit);

            if (t.empty())
                is.setstate(std::ios::badbit);
            return is;
        default:
            t += (char)c;
        }
    }
}
