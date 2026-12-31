#!/usr/bin/env bash
set -euo pipefail
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
check_startup() {
    local backend=$1 bans=$2 enabled=$3
    cat >"$work/databases.conf" <<CONF
login_server_ip: 127.0.0.1
login_server_port: $FATHENA_TEST_PORT
login_server_id: contract
login_server_pw: local-contract
login_server_db: fathena_contract
login_server_backend: $backend
ipban_db_backend: $bans
ipban_db_ip: 127.0.0.1
ipban_db_port: $FATHENA_TEST_PORT
ipban_db_id: contract
ipban_db_pw: local-contract
ipban_db_db: fathena_contract
CONF
    cat >"$work/login.conf" <<CONF
bind_ip: 127.0.0.1
login_port: 16900
ipban_enable: $enabled
log_login: no
import: $work/databases.conf
CONF
    "${LOGIN_SERVER:-./login-server}" --run-once --login-config "$work/login.conf" 2>&1 | tee "$work/startup.log"
    grep -q "Account database backend: $backend" "$work/startup.log"
    if [[ $enabled == yes ]]; then
        grep -q "IP ban database backend: $bans" "$work/startup.log"
    elif grep -q "IP ban database backend:" "$work/startup.log"; then
        exit 1
    fi
    grep -q "login-server is ready" "$work/startup.log"
    if grep -Eq "Memory leaks found|invalid pointer" "$work/startup.log"; then
        exit 1
    fi
}

for account in sql boost_mysql; do
    for ipban in sql boost_mysql; do
        check_startup "$account" "$ipban" yes
    done
done
check_startup sql invalid no
