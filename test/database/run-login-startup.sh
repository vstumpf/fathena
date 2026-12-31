#!/usr/bin/env bash
set -euo pipefail
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
for backend in sql boost_mysql; do
    cat >"$work/accounts.conf" <<CONF
login_server_ip: 127.0.0.1
login_server_port: $FATHENA_TEST_PORT
login_server_id: contract
login_server_pw: local-contract
login_server_db: fathena_contract
login_server_backend: $backend
CONF
    cat >"$work/login.conf" <<CONF
bind_ip: 127.0.0.1
login_port: 16900
ipban_enable: no
log_login: no
import: $work/accounts.conf
CONF
    "${LOGIN_SERVER:-./login-server}" --run-once --login-config "$work/login.conf" | tee "$work/startup.log"
    grep -q "Account database backend: $backend" "$work/startup.log"
    grep -q "login-server is ready" "$work/startup.log"
done
