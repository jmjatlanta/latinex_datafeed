#/bin/bash

function clean_db() {
	rm -Rf run
	rm global_filename_not_set.log
	rm global_filename_not_set.log.?
}

function start_app() {
	build/latinex_exchange/latinex_exchange test/myfix_server.xml  > latinex_exchange.log 2>&1 &
	app_pid=$!
	sleep 3
	if ps -p $app_pid > /dev/null
	then
		echo "Process successfully running have ing PID $app_pid"
		echo $app_pid > latinex_exchange.pid
	else
		echo "Process stopped before reading a steady state"
	fi
}

function stop_app() {
	application_pid=$(cat latinex_exchange.pid)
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
	clean) clean_db ;;
	restart) stop_app; start_app ;;
	*) echo "usage: $0 start|stop|restart" >&2
		exit 1
		;;
esac
