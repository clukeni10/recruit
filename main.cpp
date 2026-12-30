#include "data/Database.h"
#include "interfaces/AuthMenu.h"

int main() {
    if (!DbConnect()) return 1;
    ShowAuthMenu();
    DbDisconnect();
    return 0;
}