#include "fetch.h"

int main(void) {
    Config cfg = {0};
    SysInfo info = {0};

    load_config(&cfg);
    get_os_info(&info, &cfg);
    get_hw_info(&info, &cfg);
    render_output(&info, &cfg);
    return 0;
}