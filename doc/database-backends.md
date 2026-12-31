# Database backends

Accounts and IP bans default to the legacy MySQL client. A build with Boost.MySQL supports either backend independently for each database. Other database consumers still require the legacy client.

## Build and select a backend

With the repository submodules initialized and vcpkg bootstrapped, run the following from the repository root on Linux.

```sh
cmake --preset ci-test-linux -DENABLE_BOOST_MYSQL=ON
cmake --build build --parallel 2 --target login-server char-server tests
ctest --test-dir build -LE database --output-on-failure
```

The manifest supplies Boost.MySQL 1.88, Boost.Charconv and OpenSSL. The connection uses synchronous I/O on the login thread. To switch implementations, set the following in the login configuration import and restart the server.

```text
login_server_backend: boost_mysql
login_server_ip: 127.0.0.1
login_server_port: 3306
login_codepage: utf8mb4

ipban_enable: yes
ipban_db_backend: sql
ipban_db_ip: 127.0.0.1
ipban_db_port: 3306
ipban_codepage: utf8mb4
ipban_db_ipban_table: ipbanlist
```

Use `sql` or `boost_mysql` for either backend. Set the user, password and schema with the `id`, `pw` and `db` suffixes under `login_server_` or `ipban_db_`. The IP ban table also accepts `ipban_table` and the deprecated `ipban_ipban_table`.

For a local Unix socket, set `login_server_socket` or `ipban_db_socket` to a path such as `/var/run/mysqld/mysqld.sock`. This Boost-only setting takes precedence over the host and port. Boost uses TCP for hostnames, including localhost. The legacy client retains its own localhost socket selection.

Boost defaults to utf8mb4, accepts utf8 as an alias for utf8mb4, and also supports ascii. Unsupported encodings, unknown backends and unavailable implementations fail startup. Both implementations use the existing login credentials, account table and registry table settings. Registry keys accept either spelling, for example `global_acc_reg_num_table` and `login_server_global_acc_reg_num_table`.

With `ipban_enable: no`, startup ignores the IP ban backend and opens no ban connection. Otherwise initialization failure stops startup. A failed or malformed ban lookup denies access. Lookups check active exact IPv4 addresses and wildcard ranges after the first, second or third octet. New bans cover the /24 and use database time for creation and expiry. Cleanup removes bans at or past expiry.

Keep the existing single-writer assumption for generated IDs. Allocation uses the current maximum plus one. Boost checks idle connections before use and reconnects after fatal errors on the next operation. A failed write or commit may have reached the server. Reconcile its outcome before retrying. Use transactional tables for atomic deletion.

## Disposable contract tests

Account initialization and shutdown clear web tokens. Use only disposable local databases. The Linux helper starts a fresh Docker container, loads `sql-files/main.sql`, runs all registered contracts against cloned tables, checks login startup with both backends set to SQL, both set to Boost.MySQL, and IP banning disabled, and stops the container. It uses a dedicated test user and schema and ignores the normal account configuration.

```sh
cmake --preset ci-test-linux -DENABLE_BOOST_MYSQL=ON -DENABLE_DB_INTEGRATION_TESTS=ON
cmake --build build --parallel 2 --target database-tests
bash test/database/run-contracts.sh mysql:8.4
bash test/database/run-contracts.sh mariadb:11.4
```

Use `-DENABLE_VIP=ON` at configure time to include the VIP fields. The `database-tests` target builds the login server and contract executables. CTest runs the `database` label serially, separately from unit tests.

## Add a contract suite

Create a file such as `ExampleDbContract_test.cpp` in the module test directory. Derive the suite from `DatabaseTestFixture`, call `connectObserver(config)` and clone the domain tables with `cloneTable(target, source)`. Use `databaseBackends()` to instantiate the tests. Release any database object that writes during destruction before calling the fixture’s `TearDown()`. Register the suite with its implementation library in that directory’s CMake file.

```cmake
if(ENABLE_DB_INTEGRATION_TESTS)
    add_database_contract_test(ExampleDbContract login)
endif()
```

The shared runner and compatibility workflow pick up the new suite automatically.

## Character server

Set `char_server_backend` in `conf/inter_athena.conf` to `sql` (default) or
`boost_mysql`. Individual settings below override this default. Boost modules
share one synchronous session using character credentials and optionally
`char_server_socket`. Direct SQL consumers still need the legacy connection.
Invalid settings or selecting Boost without build support prevent startup.

- `elemental_db_backend`
- `quest_db_backend`
- `clan_db_backend`
- `pet_db_backend`
- `achievement_db_backend`
- `mercenary_db_backend`
