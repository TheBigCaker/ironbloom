int sys_argv[8]; int sys_argv_n;
int drygon_main(int argc, char** argv) { sys_argv_n = dg_argv_fill(sys_argv, 8); puts("B"); return 0; }
