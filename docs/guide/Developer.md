# BenchBar for developers

This introduction shows step by step how other programs work together with BenchBar and AppDb. All functions, structures and ARexx commands are described in [the reference](BenchBar-API.guide).

You need AmigaOS 3.2 and a C compiler. The examples were built with bebbo's amiga-gcc and the NDK 3.2; other compilers should do as well, the client modules only use exec.library and dos.library.

Everything in this drawer is under the MIT License and may be used in your own programs, commercial ones, too.

## Which way is the right one

| You want to | Use |
|---|---|
| have your program in the start menu | [a desktop file](#desktop-files), nothing to compile |
| show the programs of the start menu or start them in your own launcher, dock or file manager | [AppDb](#using-appdb), `appdb_client.c` |
| show a symbol beside the clock | [an applet](#writing-an-applet), `benchbar_client.c` |
| tell the user that a long job is done | [bar_attention()](#windows-that-need-attention), one line |
| do some of this in a script | [ARexx](#arexx) |

Your program works without BenchBar, too: All functions simply report that nobody is there. So nothing of this makes BenchBar a requirement.

## Desktop files

The start menu shows the desktop files in `SYS:S/Applications`. The drawer does not belong to BenchBar: Any program may read it, and any installation may put a file there. AppDb watches it, so a new entry is visible at once.

There are two ways: [write the file yourself](#writing-the-file-in-an-installer-script), which gives you every freedom, or [let AppRun make it](#letting-apprun-make-it), which is one line.

### A complete desktop file

```
[Desktop Entry]
Type=Application
Name=PicoPaint
GenericName=Paint program
GenericName[deutsch]=Malprogramm
Comment=Paints and converts pictures
Comment[deutsch]=Malt und wandelt Bilder
Exec=Work:Graphics/PicoPaint/PicoPaint
TryExec=Work:Graphics/PicoPaint/PicoPaint
Categories=Graphics;
```

- Name the file after your program: `PicoPaint.desktop`. This name without the ending is the id of the program for AppRun, for ARexx and for `appdb_launch()`. Do not change it later.
- The file is ISO-8859-1. `Name[deutsch]` uses the names of the languages in the Locale preferences.
- `TryExec` hides the entry when the program has been deleted. It is worth its line.
- `Comment` and `GenericName` are found by the search of the start menu. A user who types "paint" finds PicoPaint.
- Without `Icon` the icon of the program is shown.
- One category is enough. Use one of those in the table.

| Category | For |
|---|---|
| `Utility` | small tools, viewers, editors for texts |
| `Development` | compilers, editors for programmers, debuggers |
| `Education` | learning programs |
| `Game` | games |
| `Graphics` | paint programs, converters, image viewers |
| `Network` | browsers, mail, FTP, chat |
| `Office` | word processing, spreadsheets, databases |
| `Science` | mathematics, astronomy and the like |
| `AudioVideo` | players, trackers, everything with sound and video |
| `System` | disks, monitors, shells |
| `Settings` | preferences |

`AppDb CHECK` prints what is wrong with the files. The complete format is described in [Desktop entries on AmigaOS](DesktopEntries.guide).

### How the program is started

With an icon and without arguments in `Exec`, the program is started like with a double click: It gets its tooltypes, the stack of its icon and a message of the Workbench. Files that the user drops on its icon in the bar come like icons that were selected together with it.

With arguments, or without an icon, it is started like from the Shell. `Path` sets the current directory, else it is the drawer of the program. If it prints something, set `Terminal=true`.

`X-Amiga-Launch=Workbench` or `Shell` decides that against the rule.

```
Exec="Work:My Tools/Report" MONTH "last year"
```

Arguments with spaces go in double quotes. A percent sign is written `%%`. `TryExec` is a plain path without quotes.

### Icons on the window buttons

BenchBar shows the icon of your program on the buttons of its windows and joins them in a group. It recognises them by the name of the process that has opened the window, which is that of the program file in most cases.

If your program opens its windows from another process, name that:

```
StartupWMClass=PicoPaint Worker
```

If that does not help, either, there is an AmigaDOS pattern for the titles:

```
X-Amiga-WindowTitle=PicoPaint#?
```

### Writing the file in an Installer script

The place of your program is known only during the installation, so the script writes the file. `#dest` is the drawer of the program:

```
(procedure P_DESKTOP
    (
        (if (= (exists "SYS:S/Applications") 0)
            (makedir "SYS:S/Applications"))
        (textfile
            (dest "SYS:S/Applications/PicoPaint.desktop")
            (append (cat
                "[Desktop Entry]\n"
                "Type=Application\n"
                "Name=PicoPaint\n"
                "Comment=Paints and converts pictures\n"
                "Comment[deutsch]=Malt und wandelt Bilder\n"
                "Exec=\"" (tackon #dest "PicoPaint") "\"\n"
                "TryExec=" (tackon #dest "PicoPaint") "\n"
                "Categories=Graphics;\n")))))

(if (= (exists "SYS:S/Applications/PicoPaint.desktop") 0)
    (P_DESKTOP))
```

- The quotes in `Exec` are needed as soon as the path contains a space, and they do no harm otherwise.
- An existing file is kept: The user may have changed name, category or quick launch in AppDbEditor. If your program has got a new place, write it nevertheless.
- The drawer is made if it does not exist. So the entry is there when BenchBar is installed later. If you do not want that, test for the drawer and leave everything out.
- To remove the program delete the file. AppDb needs no message.

A program without an installer can offer "Add to start menu" in its own menu: It writes the same file, with its own path from `GetProgramDir()` and `NameFromLock()`. Do that only when the user asks for it.

### Letting AppRun make it

```
AppRun REGISTER "Work:Graphics/PicoPaint/PicoPaint" CATEGORY Graphics
```

AppRun makes a desktop file with name, `Exec`, `TryExec` and category. `NAME "Pico Paint"` sets another name than that of the file. Categories are those of the table above and `Other`.

| Return code | Meaning |
|---|---|
| 0 | the entry was made |
| 5 | the program has an entry already, it was left alone |
| 10 | an error, with a message: no such file, unknown category, drawer not writable |

In an Installer script AppRun can be missing, so ask for it first:

```
(if (exists "C:AppRun" (noreq))
    (run (cat "C:AppRun REGISTER \""
        (tackon #dest "PicoPaint") "\" CATEGORY Graphics")))
```

AppRun does not need a running AppDb for `REGISTER` and `UNREGISTER`.

### Being found by AppScan

AppScan and "Find programs..." in AppDbEditor enter programs that are in the list `KnownPrograms`. If you would like to have yours in the list that comes along, send its line: name of the program file, category and, if it differs, the displayed name.

```
PicoPaint;Graphics;Pico Paint
```

## Using AppDb

AppDb is a commodity that reads the desktop files, sorts them, translates the names and hands the result to everybody who asks. It does not need BenchBar. A launcher, a dock, a file manager or a menu for a joypad can be built on it without parsing a single file.

What to do:

- Compile `C/appdb_client.c` along and include `appdb.h`. dos.library has to be open.
- Call the functions from a process, not from a plain task: They wait for the answer of AppDb.
- Read the example `Examples/AppList.c`. It does everything that is described here.

```
m68k-amigaos-gcc -noixemul -IC -o AppList Examples/AppList.c \
    C/appdb_client.c
```

### Getting the list

```
const AppList *apps = appdb_get(0);

if (apps) {
    ULONG i;

    for (i = 0; i < apps->count; i++) {
        const AppEntry *e = apps->entry[i];

        if (e->flags & APPF_NODISPLAY) continue;
        Printf("%s: %s\n", (LONG)e->name, (LONG)e->command);
    }
    appdb_release(apps);
}
```

- `appdb_get()` copies nothing, all programs share one list. It never changes. Do not write into it.
- It stays valid until `appdb_release()`, even if AppDb has made a new one or was ended meanwhile.
- The programs are sorted by their names in the language of the user.
- Skip those with `APPF_NODISPLAY` in a menu, but not when you look for the program of a window.
- Strings that are not in the desktop file are `NULL`.

| Field | Contents |
|---|---|
| `id` | name of the desktop file without ending; this is what you store, not the name or the number |
| `name`, `generic_name`, `comment` | texts in the language of the user |
| `icon` | full path of an icon or a picture; try icon.library first, then datatypes |
| `program`, `command` | path of the program, and the complete command line |
| `categories` | `Utility;Viewer;`, each one followed by `;` |
| `category` | the main category, one of [the table above](#a-complete-desktop-file) or `Other`; the submenu for a start menu |
| `mime_types` | types of files it can open, `image/png;image/gif;`, or `NULL`; for programs that open files |
| `quick` | place in the quick launch area, 0 if it is not in it |

`appdb_find(apps, "PicoPaint")` returns the entry with this `id`, or `NULL`.

### Hearing about changes

Give `appdb_get()` a signal, and AppDb sends it as soon as something changes. Then get the new list:

```
LONG bit = AllocSignal(-1);
const AppList *apps = appdb_get(1UL << bit);

while (!done) {
    ULONG got = Wait((1UL << bit) | other_signals);

    if (got & (1UL << bit)) {
        const AppList *now = appdb_get(1UL << bit);
        if (now) {
            appdb_release(apps);
            apps = now;
            show_again(apps);
        }                       /* else AppDb was ended */
    }
}
appdb_unsubscribe();            /* before the signal is freed */
appdb_release(apps);
FreeSignal(bit);
```

- One signal stands for one change. The next `appdb_get()` with a signal asks for the next one.
- When AppDb ends, the signal comes, too, and `appdb_get()` returns `NULL`. The old list remains usable, only starting programs does not work any more.
- `appdb_unsubscribe()` is important. AppDb would send a signal to a task that does not exist any more.

### Starting programs

```
LONG result = appdb_launch("PicoPaint");

const char *files[] = { "Work:Pictures/Boing.iff" };
result = appdb_open("PicoPaint", files, 1);
```

AppDb decides between Workbench and Shell, sets stack and current directory and shows an error to the user if the start fails. Your program goes on at once. The program does not depend on yours, which may end before it.

| Result | Meaning |
|---|---|
| `APPDB_OK` | the start is under way |
| `APPDB_NOTFOUND` | there is no program with this id |
| `APPDB_NOTRUNNING` | AppDb is not running |
| `APPDB_NOMEM` | not enough memory |

`appdb_quick(id, place)` moves a program in the quick launch area, adds or removes it. This changes the desktop files, so do it only when the user wants it.

### Starting AppDb

BenchBar starts AppDb, but your users may not have BenchBar. The license allows you to put AppDb into your own archive.

```
if (!appdb_running() && appdb_start()) {
    for (i = 0; i < 50 && !appdb_running(); i++)
        Delay(5);
}
```

`appdb_start()` looks in the drawer of your program, then in `C:`. It returns at once; AppDb needs a moment to read the files. There is always only one AppDb, whoever started it. So do not end it when your program ends.

If you install AppDb, put it into `C:`, where all programs find it, and never replace a newer version. The Installer compares them with `(getversion "C:AppDb")`.

If there is none at all, go on without it and tell the user what is missing.

### Old and new versions

Programs that are compiled today keep working with every later AppDb: Nothing is ever removed or moved, new fields and commands are only added at the end.

The other way round your program may meet an AppDb that is older than its header. So before you use something that was added later, look at the version. It is 1 at present, and each addition tells since when it exists:

```
if (apps->version >= 2) {
    /* something that came with version 2 */
}
```

- `appdb_version()` asks the running AppDb without getting the list, 0 means that it is not running.
- A command that the running AppDb does not know returns `APPDB_UNSUPPORTED`.
- Always reach the entries through `apps->entry[i]`. Do not copy an `AppEntry` and do not make arrays of them, the structure may grow.

## Writing an applet

An applet is a program that shows a symbol beside the clock and does something useful with it. Nothing more is needed: no library, no special kind of file. BenchBar draws the symbol, the hint and the menu, in the look of the user's theme.

`Examples/HelloApplet.c` is a complete applet with a tooltype, a menu and all the good manners. Copy it and start from there. These pages explain what it does and why.

```
m68k-amigaos-gcc -noixemul -IC -o HelloApplet Examples/HelloApplet.c \
    C/benchbar_client.c
```

To try it, copy the program into the drawer `Applets` beside BenchBar and switch it on in BenchBarPrefs, or start it from the Shell. `SymbolTest` in the same drawer prints every event it gets.

### Showing the symbol

```
static ULONG pixels[BAR_SIZE_MAX * BAR_SIZE_MAX];
struct TagItem tags[] = {
    { BAR_Size,   bar_size() },
    { BAR_Pixels, (ULONG)pixels },
    { BAR_Hint,   (ULONG)"Hello" },
    { TAG_DONE,   0 }
};
struct BarSymbol *symbol = bar_open("HelloApplet", tags, &result);
```

- A pixel is `0xAARRGGBB`: alpha `0xFF` is opaque, 0 transparent. On screens with up to 256 colours there is nothing in between.
- Symbols have 16, 24 or 32 pixels, the theme of the user decides. Ask `bar_size()` and draw in that size. If you only have a picture with 16 pixels, leave `BAR_Size` out; BenchBar enlarges it.
- Instead of pixels, `BAR_ImageFile` names an icon or a picture for which there is a datatype. That is the easiest way.
- The bar can be light or dark. A picture with a dark outline or a ground of its own is visible on both.
- BenchBar copies everything. Pixels and texts may be changed or freed afterwards.

### Events

```
while (!done) {
    ULONG got = Wait(bar_signal(symbol) | SIGBREAKF_CTRL_C);

    if (got & SIGBREAKF_CTRL_C) done = TRUE;
    while (bar_event(symbol, &event)) {
        switch (event.type) {
        case BAR_EV_CLICK: ... break;
        case BAR_EV_MENU:  ... break;
        case BAR_EV_SIZE:  ... break;
        case BAR_EV_GONE:  ... break;
        }
    }
}
bar_close(symbol);
```

| Event | What to do |
|---|---|
| `BAR_EV_CLICK` | the left button; `left`, `top`, `width` and `height` tell where the symbol is, for example to open a window above it |
| `BAR_EV_MENU` | an item was chosen, `value` is its id |
| `BAR_EV_SIZE` | another theme: draw the picture with `value` pixels and send it with `bar_set()` |
| `BAR_EV_GONE` | the symbol is gone; call `bar_close()` |

Always call `bar_event()` until it returns `FALSE`, one signal may stand for several events. Ignore unknown ones. While your applet is busy, BenchBar keeps up to eight events and does not wait for it.

Combine the signal with others as you like: a timer, the port of a window, a socket.

### Changing the symbol

`bar_set()` changes what you give it, everything else stays:

```
struct TagItem change[] = {
    { BAR_Hint, (ULONG)text },
    { TAG_DONE, 0 }
};
bar_set(symbol, change);
```

The symbol is only drawn when you call it. So for a clock or a meter wait with timer.device, and call `bar_set()` only if something is different. Never loop without waiting: Many Amigas have a 68030 or less.

### The menu

```
static const struct BarMenuItem menu[] = {
    { 1, "Check now", 0 },
    { 2, "Not now", BAR_ITEM_DISABLED },
    { 3, "Quit", BAR_ITEM_LINE },
    { 0, NULL, 0 }
};
```

- `BAR_Menu` sets it, up to eight items. `BAR_ITEM_LINE` draws a line above an item.
- It opens with the right mouse button. With `BAR_ClickMenu` the left one opens it, too, for applets that are mainly a menu.
- "Quit" should be the last item.

### Rules for applets

BenchBarPrefs lists the programs in the drawer `Applets` beside BenchBar and in `SYS:Tools/Applets`. For that to work:

- **The symbol has the name of the program file.** That is how BenchBar knows them to belong together. The name has at most 31 characters and no comma.
- **Expect to be started like from the Shell, without arguments.** Read your tooltypes nevertheless, at the start: The user can edit them in BenchBarPrefs, and BenchBar then removes your symbol and starts you again. Use `GetProgramName()`, `GetProgramDir()` and `GetDiskObject()`, as in HelloApplet. Started from the Workbench there is a message, as usual.
- **End when the user removes the symbol**, that is `BAR_EV_GONE` with `BAR_GONE_REMOVED`. BenchBar also sends it to its applets when they are switched off or when it ends.
- **End if `bar_open()` fails with `BAR_EXISTS`**: You are running already.
- **Wait if BenchBar is not there** (`BAR_NOTRUNNING`, or `BAR_EV_GONE` with `BAR_GONE_QUIT`), if your program may be started on its own. Look again every five seconds.
- **Always call `bar_close()` before the end.** BenchBar survives if you do not, but it is a mistake.
- Only the task that has opened a symbol may use it.

The icon should have the tooltype `DONOTWAIT`, for users who put the applet into `SYS:WBStartup`.

### A frame that does the rest

The sources of BenchBar contain the frame of the applets that come along: `Source/applets/common/applet.c`. It reads options from tooltypes and the Shell, opens the catalog, waits for BenchBar, runs a timer and handles sizes, menu and end. The applet itself is hardly more than this:

```
static void look(int size, ULONG *pixels, char *hint)
{
    /* draw size * size pixels, write the hint */
}

int main(int argc, char **argv)
{
    static const AppletProgram me = {
        .name = "MyApplet", .again = -1, .interval = 5, .look = look
    };
    return applet_main(&me, argc, argv);
}
```

It is a part of these sources and not an official interface: It needs a catalog description with three texts, `common/locale.c` and the build of BenchBar. NetStatus in `Source/applets/netstatus` is a good model.

## Windows that need attention

Any program can highlight the button of one of its windows, for example when a long job is done or an answer is needed:

```
bar_attention(window, TRUE);
```

The highlighting ends when the user activates the window, or with `FALSE`. If the window is active already, nothing happens. No symbol is necessary, only `benchbar_client.c`.

The result tells whether it worked: `BAR_NOTRUNNING` without BenchBar, `BAR_NOTFOUND` if the window is not on the Workbench screen. Most programs can ignore it. Use it sparingly.

## ARexx

Scripts, and programs in other languages, reach the same things through two ARexx ports:

- `BENCHBAR` shows and removes symbols (`SYMBOL SET`, `SYMBOL REMOVE`) and highlights the windows of a program (`ATTENTION`). A click on the symbol of a script carries out an AmigaDOS command.
- `APPDB` lists the programs (`LIST`) and starts them (`LAUNCH`).

```
/* tell the user when it is done */
ADDRESS COMMAND 'Work:Tools/Render scene.dat'
IF SHOW('P', 'BENCHBAR') THEN DO
   ADDRESS BENCHBAR
   'ATTENTION Shell'
END
```

`Examples/Symbol.rexx` is a longer example. The commands are described in the manual of BenchBar and in [the reference](BenchBar-API.guide).

## Without the client modules

The client modules are small and only hide messages to a public port. Whoever cannot use them, for example in assembler or another language, finds the protocol in the headers: `struct BarMessage` in `benchbar.h`, `struct AppDbMessage` in `appdb.h`.

- Look for the port under `Forbid()` each time and send the message before `Permit()`.
- Both programs answer. Only `BAR_CMD_WAIT` is kept until there is an event.
- Set the version in the message, `BAR_PROTOCOL` or `APPDB_VERSION`. AppDb refuses messages with version 0.
- A list from AppDb has to be given back as `appdb_release()` does it, with the counter in front of the list.
