import os

# toolchains options
ARCH='risc-v'
CPU='nuclei'
CROSS_TOOL='gcc'

# cross_tool provides the cross compiler
# EXEC_PATH is the compiler execute path, for example, CodeSourcery, Keil MDK, IAR
# NOTE: EXEC_PATH is left empty intentionally.
#   - RT-Thread Studio sets RTT_EXEC_PATH env var automatically when launching a build.
#   - Falls back to reading .settings/ilg.gnumcueclipse.managedbuild.cross.riscv.prefs
#     (the toolchain path configured in RT-Thread Studio).
#   - For SCons builds, use: scons --exec-path=/path/to/toolchain/bin
PLATFORM = 'gcc'
PREFIX  = 'riscv-nuclei-elf-'
CC      = PREFIX + 'gcc'
EXEC_PATH = ''

def _check_exec_path(path):
    """Return True if the given path contains the required compiler."""
    if not path:
        return False
    cc = os.path.join(path, CC)
    if os.path.isfile(cc) or os.path.isfile(cc + '.exe'):
        return True
    return False

def _resolve_eclipse_var(value):
    """Resolve Eclipse ${variable} references in a path string."""
    import re
    def _replacer(match):
        var_name = match.group(1)
        # Try environment variable first
        env_val = os.environ.get(var_name)
        if env_val:
            return env_val
        # Known RT-Thread Studio install locations
        rtt_studio_hints = [
            os.path.join(os.environ.get('USERPROFILE', ''), '.rt-thread-studio'),
            r'D:\RT-ThreadStudio',
        ]
        for d in [r'C:\RT-ThreadStudio', r'D:\RT-ThreadStudio',
                   r'C:\Program Files\RT-ThreadStudio']:
            if os.path.isdir(d):
                rtt_studio_hints.insert(0, d)
        if var_name == 'toolchain_install_path':
            for base in rtt_studio_hints:
                candidate = os.path.join(base, 'repo', 'Extract', 'ToolChain_Support_Packages')
                if os.path.isdir(candidate):
                    return candidate
        return match.group(0)  # keep original if unresolvable
    return re.sub(r'\$\{([^}]+)\}', _replacer, value)

def _read_rtt_studio_toolchain_path():
    """Try to read the toolchain path from RT-Thread Studio project settings."""
    prefs_path = os.path.join(os.path.dirname(os.path.abspath(__file__)),
                              '.settings', 'ilg.gnumcueclipse.managedbuild.cross.riscv.prefs')
    if not os.path.isfile(prefs_path):
        return None
    try:
        with open(prefs_path, 'r') as f:
            for line in f:
                if line.startswith('toolchain.path.'):
                    raw = line.strip().split('=', 1)[1]
                    return _resolve_eclipse_var(raw)
    except Exception:
        pass
    return None

_env_path = os.getenv('RTT_EXEC_PATH')
if _check_exec_path(_env_path):
    EXEC_PATH = _env_path
    print("rtconfig.EXEC_PATH = %s  (from RTT_EXEC_PATH)" % EXEC_PATH)
elif _env_path:
    print("rtconfig.EXEC_PATH: RTT_EXEC_PATH='%s' is invalid (CC not found), will try auto-detection" % _env_path)
else:
    # Try RT-Thread Studio toolchain setting
    _studio_path = _read_rtt_studio_toolchain_path()
    if _check_exec_path(_studio_path):
        EXEC_PATH = _studio_path
        print("rtconfig.EXEC_PATH = %s  (from RT-Thread Studio prefs)" % EXEC_PATH)
    else:
        print("rtconfig.EXEC_PATH not set, will try auto-detection or --exec-path")

# Project name for IDE project generation (used by scons --target=eclipse etc.)
PROJECT_NAME = 'GC9005_bootloader'
VIRTUAL_FILE_NAME='GC9005LIB'
BUILD = 'debug'

# Fixed configurations below
NUCLEI_SDK_SOC = "gc9005"
NUCLEI_SDK_BOARD = "gc9005_rvstar"
NUCLEI_SDK_DOWNLOAD = "flashxip"
NUCLEI_SDK_CORE = "n600f"

if PLATFORM == 'gcc':
    # toolchains (PREFIX, CC defined above)
    CXX     = PREFIX + 'g++'
    AS      = PREFIX + 'gcc'
    AR      = PREFIX + 'ar'
    LINK    = PREFIX + 'gcc'
    GDB     = PREFIX + 'gdb'
    TARGET_EXT = 'elf'
    SIZE    = PREFIX + 'size'
    OBJDUMP = PREFIX + 'objdump'
    OBJCPY  = PREFIX + 'objcopy'
    DEVICE = ''
    #CFLAGS  = ' -ffunction-sections -fdata-sections -fno-common '
    CFLAGS  = ' -ffunction-sections -fdata-sections -fno-common -march=rv32imafc -mabi=ilp32f -mcmodel=medany -msmall-data-limit=8 -mno-save-restore'
    AFLAGS  = CFLAGS
    #LFLAGS  = ' --specs=nano.specs --specs=nosys.specs -nostartfiles -Wl,--gc-sections '
    LFLAGS  = ' --specs=nano.specs --specs=nosys.specs -nostartfiles -Wl,--gc-sections -march=rv32imafc -mabi=ilp32f -mcmodel=medany'
    _lds_dir = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
    _lds_path = os.path.join(_lds_dir, 'linkscripts','gcc_gc9005_flashxip_boot.ld')
    LFLAGS  += ' -Wl,-Map=rtthread.map -T ' + _lds_path
    LFLAGS  += ' -u _isatty -u _write -u _sbrk -u _read -u _close -u _fstat -u _lseek '
    CPATH   = ''
    LPATH   = ''

    if BUILD == 'debug':
        CFLAGS += ' -O2 -g'
        AFLAGS += ' -g'
    else:
        CFLAGS += ' -O2 -Os'

    CXXFLAGS = CFLAGS

DUMP_ACTION = OBJDUMP + ' -D -S $TARGET > rtt.asm\n'
POST_ACTION = OBJCPY + ' -O binary $TARGET rtthread.bin\n' + SIZE + ' $TARGET \n'
