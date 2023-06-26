#/bin/bash

function clean_app() {
    cd build
    rm -Rf run
    rm *.log
    rm *.log.?
}

function start_app() {
	cd build
	./datafeed_server > ../datafeed_server.log 2>&1 &
	app_pid=$!
	cd ..
	sleep 3
	if ps -p $app_pid > /dev/null
	then
		echo "Process successfully running having PID $app_pid"
		echo $app_pid > datafeed_server.pid
	else
		echo "Process stopped before reading a steady state"
	fi
}

function stop_app() {
	application_pid=$(cat datafeed_server.pid)
	echo "Stopping process, Details:"
	ps -p $application_pid
	if ps -p $application_pid > /dev/null
	then
		echo "Stopping process $application_pid"
		kill -15 $application_pid
		if [ $? -eq 0 ]; then
			echo "Process stopped successfully"
		else
			echo "Failed to stop process having pid $application_pid"
		fi
	else
		echo "Failed to stop process. Process not running"
	fi
}

case "$1" in
	start) start_app ;;
	stop) stop_app ;;
	restart) stop_app; start_app ;;
    clean) clean_app ;;
	*) echo "usage: $0 start|stop|restart" >&2
		exit 1
		;;
esac
