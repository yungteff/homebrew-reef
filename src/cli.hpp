#pragma once
#include <cstdio>
#include <cstring>

inline bool printInfo(int argc,char **argv){
    if(argc<2)return false;
    if(!strcmp(argv[1],"--version")){
        puts("Reef 0.14.3");
        return true;
    }
    if(strcmp(argv[1],"--help")&&strcmp(argv[1],"-h"))return false;
    puts("Reef - interactive aquarium wallpaper\n"
         "  reef             Start your aquarium\n"
         "  --window         Run in a resizable window\n"
         "  --eco            Limit aquarium rendering to 20 fps\n"
         "  --shop           Open the aquarium controls\n"
#ifdef __APPLE__
         "  --add-orcas      Adopt two orcas if your reef has none\n"
         "  --trace          Log wallpaper frame rate targets\n"
         "  --snapshot FILE  Save a test aquarium as PPM without touching your save\n"
         "  --showcase       Include predators and run UI checks with --snapshot\n"
         "Use the fish menu or Control+Option+F to feed anywhere."
#else
         "  --desktop        Force X11 desktop mode\n"
         "  --status         Show saved residents and balance\n"
         "  --feed-mode      Toggle click-anywhere feeding\n"
         "  --feed           Drop one serving\n"
         "  --food N         Choose food (1-3)\n"
         "  --buy N          Buy a resident (1-9)\n"
         "  --quit           Save and exit\n"
         "  --smoke          Test the renderer on an isolated tank\n"
         "Run commands for a live tank as the first argument."
#endif
    );
    return true;
}
