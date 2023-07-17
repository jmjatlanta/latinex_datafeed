#include "risk_module.h"
#include "datafeed_server.h"

void RiskModule::new_order(uint64_t db_key) {
    // for now, tell the server to process the order
    // in the future, this logic will be on a separate service
    datafeedServer->send_order(db_key);
}