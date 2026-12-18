#pragma once
#include <filesystem>
#include <fcntl.h>
#include <sys/file.h>
#include <unistd.h>
#include <stdexcept>
#include <system_error>

// Lock a stable sibling of the save. Atomic replacement changes the inode of
// the save itself. Keep this descriptor open for the entire writer lifetime.
struct SaveSession {
    int fd=-1;
    SaveSession()=default;
    SaveSession(const SaveSession&)=delete;
    SaveSession& operator=(const SaveSession&)=delete;
    ~SaveSession(){if(fd>=0)close(fd);}
    void acquire(const std::filesystem::path &file){
        std::filesystem::create_directories(file.parent_path());
        fd=open((file.string()+".lock").c_str(),O_CREAT|O_RDWR|O_CLOEXEC,0600);
        if(fd<0)throw std::system_error(errno,std::generic_category(),"Cannot open Reef lock");
        if(flock(fd,LOCK_EX|LOCK_NB)!=0){
            if(errno==EWOULDBLOCK)throw std::runtime_error("Reef is already running. Quit it before starting another copy.");
            throw std::system_error(errno,std::generic_category(),"Cannot lock Reef save");
        }
    }
};
