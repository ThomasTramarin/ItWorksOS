define dbg-log-start
    set logging enabled on
    printf "GDB logging enabled\n"
end

define dbg-log-end
    set logging enabled off
    printf "GDB logging disabled\n"
end
