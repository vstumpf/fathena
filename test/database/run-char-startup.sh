#!/usr/bin/env bash
set -euo pipefail
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
printf "bind_ip: 127.0.0.1\nchar_port: ${CHAR_TEST_PORT:-16121}\n" >"$work/char.conf"
start() {
    cat >"$work/inter.conf" <<CONF
char_server_ip: 127.0.0.1
char_server_port: $FATHENA_TEST_PORT
char_server_id: contract
char_server_pw: local-contract
char_server_db: fathena_contract
$1
CONF
    sed -n '/^log_login_db:/,$ { /^import:/!p; }' conf/inter_athena.conf >>"$work/inter.conf"
    "${CHAR_SERVER:-./char-server}" --run-once --char-config "$work/char.conf" \
        --inter-config "$work/inter.conf" >"$work/log" 2>&1
}
check() {
    local default=$1 expected=$2 sessions=$3
    start "$4" || { cat "$work/log"; exit 1; }
    grep -q 'char-server is ready' "$work/log"
    grep -q "elemental database backend: $expected" "$work/log"
    for module in elemental mercenary achievement pet clan quest; do
        if [[ $module != elemental ]]; then
            grep -q "$module database backend: $default" "$work/log"
        fi
    done
    [[ $(grep -c 'Connected shared character' "$work/log" || true) == "$sessions" ]]
}
check sql sql 0 ''
if start 'char_server_backend: unknown'; then exit 1; fi
grep -q 'Invalid char_server_backend' "$work/log"
if start 'elemental_db_backend: unknown'; then exit 1; fi
grep -q 'elemental database backend: invalid' "$work/log"
if [[ ${1:-} == legacy ]]; then
    if start 'char_server_backend: boost_mysql'; then exit 1; fi
    grep -q 'backend unavailable' "$work/log"
    exit 0
fi
check boost_mysql boost_mysql 1 'char_server_backend: boost_mysql'
check sql boost_mysql 1 'elemental_db_backend: boost_mysql'
check boost_mysql sql 1 $'char_server_backend: boost_mysql\nelemental_db_backend: sql'
start $'elemental_db_backend: sql\nquest_db_backend: boost_mysql'
grep -q 'elemental database backend: sql' "$work/log"
grep -q 'quest database backend: boost_mysql' "$work/log"
grep -q 'char-server is ready' "$work/log"
