set -eu

program=$1
examples=$2
dir=$(mktemp -d)
trap 'rm -rf "$dir"' EXIT
cd "$dir"

run() {
    code=0
    "$program" "$1" "$2" >log 2>err || code=$?
    cat log err
    test "$code" -eq "$3"
}

reject() {
    run "$1" "$2" 1
    grep -Fxq "$3" err
    test ! -s log
}

case "$3" in
    jobs|serial|limit)
        limit=3
        if [ "$3" = serial ]; then limit=1; fi
        if [ "$3" = limit ]; then limit=2; fi
        run "$examples/jobs.ini" "$limit" 0
        test ! -s err
        awk -v limit="$limit" '
            $1 == "Старт" {
                if (started[$2]++) bad=1
                if ($2 == 4 && (!done[1] || !done[2] || !done[3])) bad=1
                if ($2 == 5 && (!done[1] || !done[3])) bad=1
                if ($2 == 6 && (!done[4] || !done[5])) bad=1
                active++
                if (active > peak) peak=active
                next
            }
            $1 == "Готово" {
                if (!started[$2] || done[$2]++) bad=1
                active--
                next
            }
            { bad=1 }
            END {
                for (i=1; i<=6; i++) if (done[i] != 1) bad=1
                exit (bad || active != 0 || peak != limit || NR != 12)
            }
        ' log
        ;;
    cycle|deadlock)
        reject "$examples/$3.ini" 2 "Цикл: нет начальной или конечной задачи"
        ;;
    disconnected)
        reject "$examples/disconnected.ini" 2 "Граф несвязный"
        ;;
    invalid)
        reject "$examples/jobs.ini" 0 "Лимит должен быть целым положительным числом"
        : > test.ini
        reject test.ini 1 "Нет задач"
        printf '[a]\ncommand=true\nafter=b\n' > test.ini
        reject test.ini 1 "Неизвестная задача: b"
        printf '[a]\ncommand=true\n[a]\ncommand=true\n' > test.ini
        reject test.ini 1 "Повтор задачи: a"
        ;;
    error)
        run "$examples/error.ini" 2 1
        grep -Fxq "Ошибка задачи fail" err
        grep -Fxq "Старт slow" log
        if grep -Fq "Старт end" log; then exit 1; fi
        ;;
    cancel)
        cat > test.ini <<'INI'
[slow]
command = touch started && sleep 0.6 && touch late
[fail]
command = while [ ! -f started ]; do sleep 0.01; done; exit 2
[queued]
command = touch queued
[end]
command = touch end
after = slow, fail, queued
INI
        run test.ini 2 1
        grep -Fxq "Ошибка задачи fail" err
        test -f started
        if grep -Eq '^Старт (queued|end)$' log; then exit 1; fi
        sleep 0.8
        test ! -e late
        test ! -e queued
        test ! -e end
        ;;
    stress)
        run "$examples/../tests/stress.ini" 16 1
        grep -Fxq "Ошибка задачи fail" err
        test -f pidfile
        test ! -e end
        if grep -Fq "Старт end" log; then exit 1; fi
        ;;
    *) exit 1 ;;
esac
