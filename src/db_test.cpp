#define SC_LOCAL_DB
#include "primary.hpp"
int main(){
    speedcam::Database db;
    if(!speedcam::loadPrimary(db))return 1;
    printf("Validated %u rows\n",unsigned(db.rows.size()));
    return 0;
}
