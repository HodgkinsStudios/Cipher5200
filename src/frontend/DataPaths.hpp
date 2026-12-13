#pragma once
#include <filesystem>
#include <cstdlib>
#include <stdexcept>
#include <pwd.h>
#include <unistd.h>
namespace c52paths {
namespace fs=std::filesystem;
inline bool within(const fs::path& base,const fs::path& candidate){std::error_code ec;auto b=fs::weakly_canonical(base,ec);if(ec)return false;auto c=fs::weakly_canonical(candidate,ec);if(ec)return false;auto bi=b.begin(),ci=c.begin();for(;bi!=b.end();++bi,++ci)if(ci==c.end()||*bi!=*ci)return false;return true;}
inline fs::path root(){const char* h=std::getenv("HOME");fs::path home=h?h:"";if(!home.is_absolute()){auto* pw=getpwuid(getuid());if(pw&&pw->pw_dir)home=pw->pw_dir;}if(!home.is_absolute())throw std::runtime_error("Cannot locate a safe HOME for Cipher5200 data");auto r=home/".local/share/HodgkinsStudios/Cipher5200";if(!within(home,r))throw std::runtime_error("Cipher5200 data directory escapes HOME");for(auto d:{"bios","config","SaveStates","Screenshots","Videos","TAS","Cheats","input.cfg","bios/atari5200.rom","config/desktop.ini"})if(!within(r,r/d))throw std::runtime_error("Cipher5200 data path escapes application root");return r;}
inline fs::path output(const fs::path& root,const fs::path& candidate){if(candidate.empty()||!candidate.is_absolute()||!within(root,candidate))return {};return fs::weakly_canonical(candidate);}
}
