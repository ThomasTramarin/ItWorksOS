# --- Architecture ---

set architecture i386
set disassembly-flavor intel

# --- General ---

set pagination off
set confirm off
set breakpoint pending on
set remotetimeout 10
set backtrace limit 32

# --- Disassembly ---

set disassemble-next-line on

# --- Printing ---

set print pretty on
set print elements 64
set print array-indexes on
set print frame-arguments all
set print entry-values both

# --- History ---

set history save on
set history size 1000
set history filename build/debug/.gdb_history

# --- GDB Logging ---

set logging file build/debug/gdb.log
set logging overwrite on
set logging enabled off

# --- Python extensions ---

python
import sys
sys.path.insert(0, "scripts/gdb")
end

# --- Kernel debugging commands ---

source scripts/gdb/list.py
source scripts/gdb/commands.gdb

# --- Remote target ---

target remote localhost:1234

# --- Initial breakpoints ---

# Kernel entry
break *0x10000

# Kernel main
break kmain
