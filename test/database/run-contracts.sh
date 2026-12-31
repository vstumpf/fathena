#!/usr/bin/env bash
# Run from the source root against a new, disposable local Docker container.
set -euo pipefail
image=${1:-mysql:8.4}
build=${2:-build}
client=mysql
if [[ $image == mariadb:* ]]; then client=mariadb; fi
work=$(mktemp -d)
cleanup() {
    if [[ -n ${container:-} ]]; then docker stop "$container" >/dev/null || true; fi
    rm -rf "$work"
}
trap cleanup EXIT
mkdir "$work/socket"
container=$(docker run -d --rm -p 127.0.0.1::3306 \
    -v "$work/socket:/var/run/mysqld" \
    -e MYSQL_DATABASE=fathena_contract -e MYSQL_USER=contract \
    -e MYSQL_PASSWORD=local-contract -e MYSQL_RANDOM_ROOT_PASSWORD=yes \
    "$image" --character-set-server=utf8mb4 --collation-server=utf8mb4_general_ci \
    --log-bin-trust-function-creators=1)

query() {
    docker exec -i "$container" "$client" -h127.0.0.1 -ucontract -plocal-contract fathena_contract "$@"
}
for attempt in {1..90}; do
    if query -e 'SELECT 1' >/dev/null 2>&1; then break; fi
    sleep 1
done
query <sql-files/main.sql
FATHENA_TEST_PORT=$(docker port "$container" 3306/tcp | cut -d: -f2)
export FATHENA_TEST_PORT
export FATHENA_TEST_SOCKET="$work/socket/mysqld.sock"
ctest --test-dir "$build" -L database --no-tests=error --output-on-failure

if [[ ${3:-} == legacy ]]; then
    bash "$(dirname "$0")/run-char-startup.sh" legacy
    exit 0
fi
bash "$(dirname "$0")/run-login-startup.sh"
bash "$(dirname "$0")/run-char-startup.sh"
