# Login account database

The default build and the default `login_server_backend: sql` setting use the existing MySQL client. Boost.MySQL is optional and only handles login accounts. The other database consumers still require the legacy client.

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
```

For a local Unix socket, add `login_server_socket: /var/run/mysqld/mysqld.sock`. This Boost-only setting takes precedence over the host and port. Boost uses TCP for hostnames, including localhost. The legacy client retains its own localhost socket selection.

Boost defaults to utf8mb4, accepts utf8 as an alias for utf8mb4, and also supports ascii. Unsupported encodings, unknown backends and unavailable implementations fail startup. Both implementations use the existing login credentials, account table and registry table settings. Registry keys accept either spelling, for example `global_acc_reg_num_table` and `login_server_global_acc_reg_num_table`.

Keep the existing single-writer assumption for generated IDs. Allocation uses the current maximum plus one. Boost checks idle connections before use and reconnects after fatal errors on the next operation. A failed write or commit may have reached the server. Reconcile its outcome before retrying. Use transactional tables for atomic deletion.

## Disposable contract tests

Account initialization and shutdown clear web tokens. Use only disposable local databases. The Linux helper starts a fresh Docker container, loads `sql-files/main.sql`, runs the suite against copies of the three account tables, checks both login startup modes and stops the container. It uses a dedicated test user and schema and ignores the normal account configuration.

```sh
cmake --preset ci-test-linux -DENABLE_BOOST_MYSQL=ON -DENABLE_DB_INTEGRATION_TESTS=ON
cmake --build build --parallel 2 --target login-server AccountDbContract_test
bash test/login/accountdb/run-contract.sh mysql:8.4
bash test/login/accountdb/run-contract.sh mariadb:11.4
```

Use `-DENABLE_VIP=ON` at configure time to include the VIP fields. The integration executable is separate from the ordinary tests target and registered with the CTest label `database`.
