#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0600
#endif

#include <winsock2.h>
#include <ws2tcpip.h>
#include <stdio.h>
#include <stdlib.h>
#include <windows.h>
#include <iphlpapi.h>
#include <netioapi.h>

#pragma comment(lib, "iphlpapi.lib")

#ifndef ENABLE_VIRTUAL_TERMINAL_PROCESSING
#define ENABLE_VIRTUAL_TERMINAL_PROCESSING 0x0004
#endif

// Enable ANSI escape codes for modern Windows 10/11 terminals
void enable_ansi() {
    HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
    if (hOut == INVALID_HANDLE_VALUE) return;
    DWORD dwMode = 0;
    if (!GetConsoleMode(hOut, &dwMode)) return;
    dwMode |= ENABLE_VIRTUAL_TERMINAL_PROCESSING;
    SetConsoleMode(hOut, dwMode);
}

// Function to format bytes like the Python script
void format_bytes(double size, char* buffer, size_t buf_size) {
    const char* powers[] = {"", "K", "M", "G", "T"};
    int n = 0;
    while (size >= 1024.0 && n < 4) {
        size /= 1024.0;
        n++;
    }
    snprintf(buffer, buf_size, "%.2f %sB", size, powers[n]);
}

// Function to format speed like the Python script
void format_speed(double size, char* buffer, size_t buf_size) {
    const char* powers[] = {"", "K", "M", "G", "T"};
    int n = 0;
    while (size >= 1024.0 && n < 4) {
        size /= 1024.0;
        n++;
    }
    snprintf(buffer, buf_size, "%.2f %sB/s", size, powers[n]);
}

// Retrieve total number of bytes received and sent across interfaces
// GetIfTable2 uses 64-bit counters so it doesn't wrap around at 4GB
void get_network_stats(ULONGLONG *bytes_recv, ULONGLONG *bytes_sent) {
    PMIB_IF_TABLE2 pIfTable = NULL;
    if (GetIfTable2(&pIfTable) == NO_ERROR) {
        *bytes_recv = 0;
        *bytes_sent = 0;
        for (ULONG i = 0; i < pIfTable->NumEntries; i++) {
            *bytes_recv += pIfTable->Table[i].InOctets;
            *bytes_sent += pIfTable->Table[i].OutOctets;
        }
        FreeMibTable(pIfTable);
    }
}

int main() {
    enable_ansi();

    ULONGLONG initial_received = 0, initial_sent = 0;
    ULONGLONG last_received = 0, last_sent = 0;
    
    // Initialize stats
    get_network_stats(&initial_received, &initial_sent);
    last_received = initial_received;
    last_sent = initial_sent;
    
    // Hide cursor using ANSI
    printf("\x1b[?25l");
    printf("Network Monitor Started...\n");
    printf("Initializing data gathering...\n\n");
    
    while (1) {
        Sleep(1000); // Wait roughly 1 second
        
        ULONGLONG current_received = 0, current_sent = 0;
        get_network_stats(&current_received, &current_sent);
        
        ULONGLONG recv_delta = current_received - last_received;
        ULONGLONG sent_delta = current_sent - last_sent;
        
        ULONGLONG session_recv = current_received - initial_received;
        ULONGLONG session_sent = current_sent - initial_sent;
        ULONGLONG total_usage = session_recv + session_sent;
        
        char speed_recv_str[32], speed_sent_str[32];
        char session_recv_str[32], session_sent_str[32], total_usage_str[32];
        
        format_speed((double)recv_delta, speed_recv_str, sizeof(speed_recv_str));
        format_speed((double)sent_delta, speed_sent_str, sizeof(speed_sent_str));
        
        format_bytes((double)session_recv, session_recv_str, sizeof(session_recv_str));
        format_bytes((double)session_sent, session_sent_str, sizeof(session_sent_str));
        format_bytes((double)total_usage, total_usage_str, sizeof(total_usage_str));
        
        // Clear screen and redraw (simulating a GUI app refresh but in terminal)
        printf("\x1b[2J\x1b[H"); 

        printf("\x1b[1;36m=================================================\x1b[0m\n");
        printf("\x1b[1;37m                 NETWORK MONITOR                 \x1b[0m\n");
        printf("\x1b[1;36m=================================================\x1b[0m\n\n");
        
        printf("  \x1b[1;32mDownload Speed\x1b[0m : %-20s\n", speed_recv_str);
        printf("  \x1b[1;33mUpload Speed\x1b[0m   : %-20s\n\n", speed_sent_str);
        
        printf("  \x1b[1;34mSession Downloaded\x1b[0m  : %-15s\n", session_recv_str);
        printf("  \x1b[1;35mSession Uploaded\x1b[0m    : %-15s\n", session_sent_str);
        printf("  \x1b[1;31mTotal Session Usage\x1b[0m : %-15s\n", total_usage_str);
        
        printf("\n\x1b[1;36m=================================================\x1b[0m\n");
        printf("\x1b[90mUpdates every second. Press Ctrl+C to exit.\x1b[0m\n");
        
        last_received = current_received;
        last_sent = current_sent;
    }
    
    // Unreachable, but normally you'd show cursor again
    printf("\x1b[?25h");
    return 0;
}
