#include "datafeed_server.h"
#include <signal.h>
#include <memory>

std::shared_ptr<DatafeedServer> s;

void process_signal(int signal)
{
    s->shutdown();
}

int main()
{
    signal(SIGINT, process_signal);
    s = std::make_shared<DatafeedServer>("../test/myfix_client.xml");
    s->run();
    std::cerr << "Server shutdown cleanly" << std::endl;
    return 0;
}