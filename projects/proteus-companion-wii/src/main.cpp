#include <proteus/core.h>
#include <proteus/net.h>

#include <gccore.h>
#include <network.h>
#include <ogc/color.h>
#include <ogc/conf.h>
#include <ogc/console.h>
#include <ogc/system.h>
#include <ogc/video.h>
#include <wiiuse/wpad.h>

#include <cstdio>
#include <cstring>

namespace {

void show_network() {
    std::puts("Network");
    if (proteus_net_init() != 0) {
        std::printf("  Stack: unavailable (%s)\n", proteus_net_error());
        std::puts("  IPv4: unavailable");
        std::puts("  MAC: unavailable");
        return;
    }

    char configured_ip[16]{};
    char netmask[16]{};
    char gateway[16]{};
    const bool configured = if_config(configured_ip, netmask, gateway, true, 3) == 0;
    const in_addr address{net_gethostip()};
    char ip[INET_ADDRSTRLEN]{};
    const char* printable_ip = inet_ntop(AF_INET, &address, ip, sizeof(ip));
    std::printf("  Stack: initialized\n  IPv4: %s\n",
        configured ? configured_ip :
        (printable_ip && address.s_addr != 0 ? printable_ip : "not configured"));
    std::printf("  DHCP: %s\n", configured ? "configured" : "unavailable");
    if (configured) {
        std::printf("  Netmask: %s\n  Gateway: %s\n", netmask, gateway);
    }

    uint8_t mac[6]{};
    if (net_get_mac_address(mac) == 0) {
        std::printf("  MAC: %02X:%02X:%02X:%02X:%02X:%02X\n",
            mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);
    } else {
        std::puts("  MAC: unavailable");
    }
}

void draw_status() {
    std::printf("%sPROTEUS COMPANION%s\n", CONSOLE_WHITE, CONSOLE_RESET);
    std::puts("Wii diagnostics | press HOME to exit");
    std::puts("");
    std::puts("System");
    std::printf("  Platform: Nintendo Wii (RVL)\n");
    std::printf("  Proteus Engine: %s\n", proteus_version());
    std::printf("  Companion build: %s\n", PROTEUS_COMPANION_BUILD_ID);
    std::printf("  Hollywood revision: 0x%08lX\n",
        static_cast<unsigned long>(SYS_GetHollywoodRevision()));
    std::printf("  Region code: %ld | video mode: %u\n",
        static_cast<long>(CONF_GetRegion()), static_cast<unsigned>(SYS_GetVideoMode()));
    std::printf("  libogc arena: %lu bytes\n",
        static_cast<unsigned long>(SYS_GetArena1Size()));
    std::puts("");
    show_network();
    std::puts("");
    std::puts("SDK Connection Status");
    std::puts("  Desktop session: disconnected");
    std::puts("  Companion transport: not started");
}

} // namespace

int main() {
    VIDEO_Init();
    WPAD_Init();

    GXRModeObj* mode = VIDEO_GetPreferredMode(nullptr);
    if (!mode) return 1;
    void* framebuffer = MEM_K0_TO_K1(SYS_AllocateFramebuffer(mode));
    if (!framebuffer) return 1;

    VIDEO_Configure(mode);
    VIDEO_SetNextFramebuffer(framebuffer);
    VIDEO_SetBlack(FALSE);
    VIDEO_Flush();
    CON_Init(framebuffer, 20, 20, mode->fbWidth - 40, mode->xfbHeight - 40,
        mode->fbWidth * VI_DISPLAY_PIX_SZ);
    VIDEO_ClearFrameBuffer(mode, framebuffer, COLOR_RED);
    VIDEO_WaitVSync();
    if (mode->viTVMode & VI_NON_INTERLACE) VIDEO_WaitVSync();

    draw_status();
    for (;;) {
        WPAD_ScanPads();
        if (WPAD_ButtonsDown(0) & WPAD_BUTTON_HOME) break;
        VIDEO_WaitVSync();
    }

    proteus_net_quit();
    return 0;
}
