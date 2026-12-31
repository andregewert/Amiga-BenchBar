#!/usr/bin/env python3
# mkdist.py - builds the Aminet archive BenchBar.lha from the built tree
#
# Copyright (c) 2026 André Gewert <agewert@ubergeek.de>, MIT License
#
# Creates dist/BenchBar/ with the programs, their catalogs and desktop files
# laid out as in bin/ (BenchBar runs from the archive), the installer, the
# manuals (bin/BenchBar.guide, bin/AppDb.guide), the drawer Developer with the public interfaces
# (introduction and reference: build/BenchBar-*.guide), the sources, which
# build without git, and icons: Modern Icons next to the files and a
# complete set of every style in Icons/<Style>/. Then packs it with lha. The
# common parts come from amiga-devkit/tools/distlib.py. Run "make dist".

import os, re, shutil, sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from icons import ROOT, WBDRAWER, WBTOOL, WBPROJECT  # noqa: E402  (registers the motifs)
from distlib import copy, copytree, copy_devkit, package_icons, pack  # noqa: E402

NAME = 'BenchBar'
DRAWER_ICON = NAME + '-Drawer'      # Icons/<Style>/: icon of the package drawer
DIST = os.path.join(ROOT, 'dist')
PKG = os.path.join(DIST, NAME)
PROGRAMS = ('BenchBar', 'BenchBarPrefs', 'AppDb', 'AppDbEditor', 'AppRun', 'AppScan')
APPLETS = ('NetStatus', 'PolarClock', 'BinaryClock', 'SysMeter', 'ClipHistory', 'Notes', 'Screenshot', 'HeraldCenter')
CATALOGS = PROGRAMS + tuple('BenchBar-' + name for name in ('NetStatus', 'Clocks', 'SysMeter', 'ClipHistory', 'Notes', 'Screenshot', 'HeraldCenter'))
MANUALS = ('BenchBar.guide', 'AppDb.guide')     # one refers to the other
# Developer/: what other programs and scripts need, file in the repository
DEVELOPER = (('C', ('api/benchbar.h', 'api/benchbar_rexx.h', 'api/benchbar_client.c', 'appdb/include/appdb.h',
                    'appdb/include/applist.h', 'appdb/include/appdb_rexx.h', 'appdb/client/appdb_client.c')),
             ('Examples', ('api/example/HelloApplet.c', 'api/example/SymbolTest.c', 'api/example/Symbol.rexx',
                           'appdb/client/example/AppList.c')))
# the examples as programs, file in bin/
EXAMPLES = ('Applets/HelloApplet', 'Applets/SymbolTest', 'AppList')
GUIDES = ('BenchBar-Dev.guide', 'BenchBar-API.guide', 'appdb/DesktopEntries.guide')     # make guide, file in build/
# the values of face_colours in applets/clocks/faces.c, switched off
CLOCK_TOOLTYPES = ('DONOTWAIT', '(CLICK=SYS:Prefs/Time)', '(HOURCOLOR=#FFD040)', '(MINUTECOLOR=#60D0FF)',
                   '(OFFCOLOR=#505060)', '(GROUNDCOLOR=#101018)')


def check_installer():
    """ the installer writes the desktop files of the two programs itself if
        everything goes into one drawer: compare them with the real ones  """
    with open(os.path.join(ROOT, 'package', 'Install'), encoding='latin-1') as f:
        script = f.read()
    for name, path in (('BenchBarPrefs', 'prefs'), ('AppDbEditor', os.path.join('appdb', 'editor'))):
        block = script[script.index('(dest "SYS:S/Applications/%s.desktop")' % name):]
        block = block[:block.index('))))')]
        block = re.sub(r'\(tackon #dest "(.*?)"\)', r'"DIR/\1"', block[block.index('(cat'):])
        text = ''.join(re.findall(r'"((?:\\.|[^"\\])*)"', block)).replace('\\n', '\n').replace('\\"', '')
        with open(os.path.join(ROOT, path, name + '.desktop'), encoding='latin-1') as f:
            real = re.sub(r'(?m)^((?:Try)?Exec=).*/', r'\1DIR/', f.read())
        if text != real:
            sys.exit('package/Install: %s.desktop differs:\n%s---\n%s' % (name, text, real))


def main():
    check_installer()
    b = lambda *p: os.path.join(ROOT, *p)
    shutil.rmtree(DIST, ignore_errors=True)
    os.makedirs(PKG)

    for name in PROGRAMS:
        copy(b('bin', name), os.path.join(PKG, name))
    copy(b('appdb', 'appscan', 'KnownPrograms'), os.path.join(PKG, 'KnownPrograms'))
    for name in APPLETS:
        copy(b('bin', 'Applets', name), os.path.join(PKG, 'Applets', name))
    # not all of bin/: it may hold files of a test on the Amiga
    languages = sorted(f[:-3] for f in os.listdir(b('catalogs')) if f.endswith('.ct'))
    for lang in languages:
        for name in CATALOGS:
            copy(b('bin', 'Catalogs', lang, name + '.catalog'),
                 os.path.join(PKG, 'Catalogs', lang, name + '.catalog'))
    for d in (b('appdb', 'examples'), b('appdb', 'editor'), b('prefs')):
        for f in sorted(os.listdir(d)):
            if f.endswith('.desktop'):
                copy(os.path.join(d, f), os.path.join(PKG, 'Applications', f))
    copytree(b('themes'), os.path.join(PKG, 'Themes'))
    copy(b('package', NAME + '.readme'), os.path.join(PKG, NAME + '.readme'))
    copy(b('package', 'Install'), os.path.join(PKG, 'Install'))
    # starts BenchBar from WBStartup if everything is in one drawer
    copy(b('package', 'Startup'), os.path.join(PKG, 'Startup', NAME))
    copy(b('LICENSE'), os.path.join(PKG, 'LICENSE'))
    for f in MANUALS:
        copy(b('bin', f), os.path.join(PKG, f))

    for name in GUIDES:
        copy(b('build', name), os.path.join(PKG, 'Developer', os.path.basename(name)))
    for f in EXAMPLES:
        copy(b('bin', f), os.path.join(PKG, 'Developer', 'Examples', os.path.basename(f)))
    for d, files in DEVELOPER:
        for f in files:
            copy(b(f), os.path.join(PKG, 'Developer', d, os.path.basename(f)))

    # sources in the layout of the repository, so "make" works there
    src = os.path.join(PKG, 'Source')
    for d in ('src', 'api', 'common', 'prefs', 'applets', 'test', 'themes', 'tools', 'catalogs', 'package', 'docs'):
        copytree(b(d), os.path.join(src, d), ignore=('__pycache__', 'build', 'bin', 'hosttest', 'netstatustest', 'heraldtest', 'clockstest', 'metertest', 'cliptest', 'notestest', 'shottest'))
    # a submodule: without the files that only matter in its repository, the devkit is there once
    copytree(b('appdb'), os.path.join(src, 'appdb'),
             ignore=('.*', 'CLAUDE.md', 'amiga-devkit', '__pycache__', 'build', 'bin', 'dist', 'icons'))
    for f in ('Makefile', 'README.md', 'README.de.md', 'CLAUDE.md', 'LICENSE'):
        copy(b(f), os.path.join(src, f))
    copy_devkit(os.path.join(src, 'amiga-devkit'))

    mv = dict(default_tool='SYS:Utilities/MultiView')
    icons = [('Install', 'install', WBPROJECT,
              dict(default_tool='Installer', tooltypes=('APPNAME=BenchBar', 'MINUSER=AVERAGE'))),
             # DONOTWAIT: in WBStartup the Workbench must not wait for its end
             ('BenchBar', 'benchbar', WBTOOL, dict(stack=32768, tooltypes=('DONOTWAIT',))),
             ('Startup/BenchBar', 'benchbar', WBPROJECT,
              dict(default_tool='BenchBar', stack=32768, tooltypes=('DONOTWAIT',))),
             ('AppDb', 'appdb', WBTOOL, dict(stack=16384, tooltypes=('DONOTWAIT',))),
             ('AppDbEditor', 'editor', WBTOOL, dict(stack=32768)),
             ('Applets/NetStatus', 'netstatus', WBTOOL,
              dict(stack=16384, tooltypes=('DONOTWAIT', '(CLICK=SYS:WBStartup/Network)', '(CLICK=SYS:WBStartup/Roadie)',
                                          '(INTERVAL=5)'))),
             ('Applets/PolarClock', 'polar', WBTOOL,
              dict(stack=16384, tooltypes=CLOCK_TOOLTYPES)),
             ('Applets/BinaryClock', 'binary', WBTOOL,
              dict(stack=16384, tooltypes=CLOCK_TOOLTYPES)),
             ('Applets/SysMeter', 'meter', WBTOOL,
              dict(stack=16384, tooltypes=('DONOTWAIT', '(CLICK=SYS:Tools/ShowConfig)', '(INTERVAL=2)',
                                           '(CPUCOLOR=#60F080)', '(HIGHCOLOR=#FF5048)', '(CHIPCOLOR=#60D0FF)',
                                           '(FASTCOLOR=#FFD040)', '(OFFCOLOR=#505060)', '(GROUNDCOLOR=#101018)'))),
             ('Applets/ClipHistory', 'clip', WBTOOL,
              dict(stack=16384, tooltypes=('DONOTWAIT',))),
             ('Applets/Notes', 'notes', WBTOOL,
              dict(stack=32768, tooltypes=('DONOTWAIT', '(CLICK=SYS:Utilities/MultiView ENVARC:BenchBar/Notes)', '(BORDERLESS=YES)'))),
             ('Applets/Screenshot', 'camera', WBTOOL,
              dict(stack=16384, tooltypes=('DONOTWAIT', '(DRAWER=SYS:Screenshots)'))),
             ('Applets/HeraldCenter', 'bubble', WBTOOL,
              dict(stack=16384, tooltypes=('DONOTWAIT', '(INTERVAL=3)'))),
             ('BenchBarPrefs', 'prefs', WBTOOL, dict(stack=32768)),
             (NAME + '.readme', 'readme', WBPROJECT, mv),
             ('LICENSE', 'license', WBPROJECT, mv)]
    icons += [(f, 'readme', WBPROJECT, mv) for f in MANUALS]
    icons += [('Developer/' + os.path.basename(name), 'readme', WBPROJECT, mv) for name in GUIDES]
    icons += [('Developer/%s/%s' % (d, os.path.basename(f)), 'readme', WBPROJECT, mv)
              for d, files in DEVELOPER for f in files]
    for d in ['Applets', 'Applications', 'Catalogs', 'Developer', 'Developer/C', 'Developer/Examples', 'Icons',
              'Source', 'Themes'] + ['Catalogs/' + l for l in languages]:
        icons.append((d, 'drawer', WBDRAWER, {}))
    # the drawer is called like the program, whose icon is BenchBar.info
    package_icons(PKG, NAME, icons, DRAWER_ICON)

    pack(DIST, NAME)


if __name__ == '__main__':
    main()
