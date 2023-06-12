#!/bin/bash

CPP_DIR=/home/jmjatlanta/Development/cpp

CREATE_TABLE=$CPP_DIR/create_table/build/create_table
SQL_FILE=$CPP_DIR/../python/latinex_scraper/latinex_mysql_db.sql

$CREATE_TABLE $SQL_FILE $1
