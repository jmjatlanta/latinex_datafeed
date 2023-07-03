#/bin/bash

function clean_app() {
    echo "cleaning all"
    ./exchange.sh clean
    ./datafeed.sh clean
    ../latinex_website/webserver.sh clean
}

function start_app() {
    echo "starting all"
    ./exchange.sh start
    ./datafeed.sh start
    ./trade_bot.sh start
    ../latinex_website/webserver.sh start
}

function stop_app() {
    echo "stopping all"
    ./trade_bot.sh stop
    ./datafeed.sh stop
    ./exchange.sh stop
    ../latinex_website/webserver.sh stop
}

case "$1" in
	start) start_app ;;
	stop) stop_app ;;
	restart) stop_app; clean_app; start_app ;;
    clean) clean_app ;;
	*) echo "usage: $0 start|stop|restart" >&2
		exit 1
		;;
esac
