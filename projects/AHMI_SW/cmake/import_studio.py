"""Read Studio-generated makefiles and refresh only the CMake source manifest."""

import argparse
from pathlib import Path
import re

SOURCE_VARIABLES = {'C_SRCS', 'CPP_SRCS', 'CXX_SRCS', 'CC_SRCS', 'C_UPPER_SRCS',
                    'S_SRCS', 'S_UPPER_SRCS', 'ASM_SRCS'}


def cmake_path(path, sdk):
    relative = path.resolve().relative_to(sdk).as_posix()
    return '"${GC9005_SDK_ROOT}/' + relative + '"'


def import_manifest(project, studio_build, output):
    project = project.resolve()
    sdk = project.parents[1]
    debug = (project / studio_build).resolve()
    makefile = (debug / 'makefile').read_text(encoding='utf-8', errors='replace')
    groups = re.findall(r'^-include\s+((?:\S+/)?subdir\.mk)\s*$', makefile, re.M)
    # Studio emits an optional root include even when no root sources exist.
    groups = [g for g in groups if g != 'subdir.mk' or (debug / g).is_file()]
    if not groups:
        raise ValueError('No active Studio source groups found in ' + str(debug / 'makefile'))
    sources = []
    include_groups = {}
    for group in groups:
        content = (debug / group.strip()).read_text(encoding='utf-8', errors='replace')
        blocks = re.findall(r'^([A-Z_]+)\s*\+=\s*\\\r?\n(.*?)(?=\n\s*\n|\Z)', content, re.M | re.S)
        for variable, body in blocks:
            if variable not in SOURCE_VARIABLES:
                continue
            for value in body.replace('\\\n', '\n').splitlines():
                value = value.strip().rstrip('\\').strip()
                if not value:
                    continue
                source = Path(value)
                if not source.is_absolute():
                    source = debug / source
                source = source.resolve()
                if not source.is_file():
                    raise FileNotFoundError(source)
                sources.append(source)
        for command in content.splitlines():
            if not command.startswith('\t') or not re.search(r'riscv-nuclei-elf-(gcc|g\+\+).*\s-c\s', command):
                continue
            kind = 'CXX' if 'riscv-nuclei-elf-g++' in command else ('ASM' if 'assembler-with-cpp' in command else 'C')
            includes = tuple(dict.fromkeys(Path(p).resolve() for p in re.findall(r'-I"([^\"]+)"', command)))
            if kind in include_groups and includes != include_groups[kind]:
                raise ValueError('Different per-file include paths require explicit CMake handling: ' + kind)
            include_groups[kind] = includes
    if len(sources) != len(set(sources)):
        raise ValueError('Duplicate sources in the active Studio makefiles')
    if set(include_groups) != {'C', 'CXX', 'ASM'}:
        raise ValueError('Expected C, CXX and ASM command groups')

    lines = ['# Imported from the active Studio Debug makefiles; no Studio file is modified.',
             '# Refresh with: python cmake/import_studio.py',
             '# Review this snapshot after changing RT-Thread Settings or source membership.',
             'set(GC9005_STUDIO_SOURCES']
    lines += ['    ' + cmake_path(p, sdk) for p in sources]
    lines += [')', '']
    for kind in ('C', 'CXX', 'ASM'):
        lines += ['set(GC9005_STUDIO_' + kind + '_INCLUDES']
        lines += ['    ' + cmake_path(p, sdk) for p in include_groups[kind]]
        lines += [')', '']
    output.parent.mkdir(parents=True, exist_ok=True)
    output.write_text('\n'.join(lines), encoding='utf-8')
    print('Imported', len(sources), 'source files from', len(groups), 'Studio groups.')
    print('Updated only:', output)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--project', type=Path, default=Path(__file__).resolve().parents[1])
    parser.add_argument('--studio-build', default='Debug')
    parser.add_argument('--output', type=Path, default=Path(__file__).resolve().with_name('studio_sources.cmake'))
    args = parser.parse_args()
    import_manifest(args.project, args.studio_build, args.output)
