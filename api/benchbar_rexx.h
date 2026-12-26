/**
 * @file benchbar_rexx.h
 * @brief ARexx port of BenchBar: symbols beside the clock and windows that
 *        need attention, for scripts.
 *
 * The port is called BENCHBAR. Commands (upper or lower case):
 * - SYMBOL SET name [IMAGE file] [HINT text] [COMMAND command]: shows a
 *   symbol beside the clock, or changes what is given of one. A click on it
 *   carries out the AmigaDOS command.
 * - SYMBOL REMOVE name: removes it. Only symbols of scripts can be changed
 *   and removed. They stay after the end of the script.
 * - ATTENTION program [OFF]: highlights the buttons of all windows of a
 *   program, or ends that. It is named by its desktop file without
 *   ".desktop", by its name in the start menu or by its program file.
 *
 * The arguments follow the rules of AmigaDOS: what contains spaces has to be
 * in "", in which *" stands for " and ** for *. Files need their
 * full path, since the bar has another current directory.
 *
 * RC is 0, 5 if there is no such symbol or window, or 10 for all other errors.
 *
 * @code
 * ADDRESS BENCHBAR
 * 'SYMBOL SET "Backup" IMAGE "SYS:Utilities/Clock.info" HINT "Backup is running"'
 * ADDRESS COMMAND 'Copy Work: Backup: ALL QUIET'
 * 'SYMBOL REMOVE "Backup"'
 * 'ATTENTION Shell'
 * @endcode
 *
 * Symbol.rexx is a longer example. Programs should use the interface of
 * benchbar.h, which reports clicks and offers a context menu.
 */
#ifndef BENCHBAR_REXX_H
#define BENCHBAR_REXX_H

#define BAR_REXX_PORT "BENCHBAR"    /**< name of the port */

#endif
