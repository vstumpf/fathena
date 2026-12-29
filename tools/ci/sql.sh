#!/usr/bin/env bash

function aborterror {
	echo $@
	exit 1
}

# Github Actions default login data
DB_ROOT=root
DB_ROOTPW=root
# rAthena default MySQL data
DB_HOST=localhost
DB_NAME=ragnarok
DB_USER=ragnarok
DB_PASS=ragnarok

mysql -u $DB_ROOT -p$DB_ROOTPW -e "CREATE DATABASE $DB_NAME;" || aborterror "Unable to create database."
mysql -u $DB_ROOT -p$DB_ROOTPW $DB_NAME < sql-files/main.sql || aborterror "Unable to import main database."
mysql -u $DB_ROOT -p$DB_ROOTPW $DB_NAME < sql-files/logs.sql || aborterror "Unable to import logs database."
mysql -u $DB_ROOT -p$DB_ROOTPW $DB_NAME < sql-files/roulette_default_data.sql || aborterror "Unable to import roulette table."
mysql -u $DB_ROOT -p$DB_ROOTPW -e "CREATE USER '$DB_USER'@'$DB_HOST' IDENTIFIED BY '$DB_PASS';" || aborterror "Unable to create database user."
mysql -u $DB_ROOT -p$DB_ROOTPW -e "GRANT SELECT,INSERT,UPDATE,DELETE ON $DB_NAME.* TO '$DB_USER'@'$DB_HOST';" || aborterror "Unable to grant database privileges."

# Use the local Unix socket for caching_sha2_password authentication in CI.
mkdir -p conf/import || aborterror "Unable to create configuration directory."
cat >> conf/import/inter_conf.txt <<EOF_CONFIG || aborterror "Unable to configure database hosts."

login_server_ip: $DB_HOST
ipban_db_ip: $DB_HOST
char_server_ip: $DB_HOST
map_server_ip: $DB_HOST
web_server_ip: $DB_HOST
log_db_ip: $DB_HOST
EOF_CONFIG
