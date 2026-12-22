#define HELM_IMPLMENT
#include "../helm.h"

void conf()
{
    helm_init();
    helm_add_file("main.c");
    // helm_add_file("main.cpp");
    helm_add_dir("src");
    helm_add_dir("src2");
    helm_add_incl("include");
    helm_add_lib_path("/usr/X11R6/lib");
    helm_link_lib("X11");
    helm_set_exe_name("test");
}