/*
 * The vendor library calls this optional interactive hook from calibration
 * debug points.  Production E100 builds are non-interactive; app_cmd.c keeps
 * its strong implementation for the imported diagnostic executable.
 */
#if defined(__GNUC__)
__attribute__((weak))
#endif
int cmd_debug(void)
{
    return 0;
}
