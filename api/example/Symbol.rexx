/* Symbol.rexx - example for the ARexx port of BenchBar
 *
 * Shows a symbol while something takes its time, and highlights the windows
 * of a program at the end:
 *
 *   rx Symbol.rexx [program]
 *
 * Copyright (c) 2026 André Gewert, MIT License
 */
OPTIONS FAILAT 11
PARSE ARG program
IF program = '' THEN program = 'Shell'

IF ~SHOW('P', 'BENCHBAR') THEN DO
   SAY 'BenchBar is not running.'
   EXIT 10
END
ADDRESS BENCHBAR

/* the bar needs the arguments in "", so the strings of ARexx are in '' */
'SYMBOL SET "Example" IMAGE "SYS:Utilities/Clock.info" COMMAND "SYS:Utilities/Clock"'
IF RC > 0 THEN DO
   SAY 'The symbol cannot be shown, RC =' RC
   EXIT RC
END

DO i = 1 TO 5
   'SYMBOL SET "Example" HINT "Step' i 'of 5"'
   ADDRESS COMMAND 'Wait 3'
END
'SYMBOL REMOVE "Example"'

'ATTENTION "'program'"'
IF RC = 5 THEN SAY 'There is no window of' program'.'
