import customtkinter as ctk
import psutil
import time
import threading

class NetworkMonitorApp(ctk.CTk):
    def __init__(self):
        super().__init__()

        # Window setup
        self.title("Network Monitor")
        self.geometry("400x600")
        self.resizable(False, False)
        
        # Theme
        ctk.set_appearance_mode("Dark")
        ctk.set_default_color_theme("blue")

        # Data storage
        self.initial_received = 0
        self.initial_sent = 0
        self.last_received = 0
        self.last_sent = 0
        self.last_time = time.time()
        self.running = True

        # Initialize stats
        self.init_stats()

        # UI Layout
        self.create_widgets()

        # Start monitoring
        self.after(1000, self.update_network_stats)

    def init_stats(self):
        counters = psutil.net_io_counters()
        self.initial_received = counters.bytes_recv
        self.initial_sent = counters.bytes_sent
        self.last_received = counters.bytes_recv
        self.last_sent = counters.bytes_sent
        self.last_time = time.time()

    def create_widgets(self):
        # Title
        self.title_label = ctk.CTkLabel(
            self, 
            text="Network Monitor", 
            font=("Roboto Medium", 24)
        )
        self.title_label.pack(pady=20)

        # Container for cards
        self.cards_frame = ctk.CTkFrame(self, fg_color="transparent")
        self.cards_frame.pack(fill="both", expand=True, padx=20)

        # Download Speed Card
        self.download_card = self.create_stat_card(
            self.cards_frame, "Download Speed", "0 KB/s", "green"
        )
        self.download_card.pack(fill="x", pady=5)

        # Upload Speed Card
        self.upload_card = self.create_stat_card(
            self.cards_frame, "Upload Speed", "0 KB/s", "orange"
        )
        self.upload_card.pack(fill="x", pady=5)

        # Session Download Card
        self.download_total_card = self.create_stat_card(
            self.cards_frame, "Session Downloaded", "0 B", "blue"
        )
        self.download_total_card.pack(fill="x", pady=5)

        # Session Upload Card
        self.upload_total_card = self.create_stat_card(
            self.cards_frame, "Session Uploaded", "0 B", "purple"
        )
        self.upload_total_card.pack(fill="x", pady=5)

        # Total Usage Card
        self.usage_total_card = self.create_stat_card(
            self.cards_frame, "Total Session Usage", "0 B", "red"
        )
        self.usage_total_card.pack(fill="x", pady=5)
        
        # Footer
        self.footer_label = ctk.CTkLabel(
            self,
            text="Updates every second",
            font=("Roboto", 10),
            text_color="gray"
        )
        self.footer_label.pack(side="bottom", pady=10)

    def create_stat_card(self, parent, title, initial_value, color_theme):
        card = ctk.CTkFrame(parent)
        
        # Inner layout
        title_label = ctk.CTkLabel(
            card, 
            text=title, 
            font=("Roboto", 14),
            text_color="gray"
        )
        title_label.pack(anchor="w", padx=15, pady=(5, 0))
        
        value_label = ctk.CTkLabel(
            card, 
            text=initial_value, 
            font=("Roboto Medium", 20)
        )
        value_label.pack(anchor="w", padx=15, pady=(0, 5))
        
        # Store reference to update later
        card.value_label = value_label
        return card

    def format_bytes(self, size):
        # 2**10 = 1024
        power = 2**10
        n = 0
        power_labels = {0 : '', 1: 'K', 2: 'M', 3: 'G', 4: 'T'}
        while size > power:
            size /= power
            n += 1
        return f"{size:.2f} {power_labels[n]}B"

    def format_speed(self, size):
        # Speed is bytes per second
        power = 2**10
        n = 0
        power_labels = {0 : '', 1: 'K', 2: 'M', 3: 'G', 4: 'T'}
        while size > power:
            size /= power
            n += 1
        return f"{size:.2f} {power_labels[n]}B/s"

    def update_network_stats(self):
        try:
            counters = psutil.net_io_counters()
            current_received = counters.bytes_recv
            current_sent = counters.bytes_sent
            current_time = time.time()

            # Calculate delta
            time_delta = current_time - self.last_time
            if time_delta >= 1.0: # Update roughly every second
                bytes_recv_delta = current_received - self.last_received
                bytes_sent_delta = current_sent - self.last_sent
                
                speed_recv = bytes_recv_delta / time_delta
                speed_sent = bytes_sent_delta / time_delta

                # Calculate Session Total
                session_downloaded = current_received - self.initial_received
                session_uploaded = current_sent - self.initial_sent
                total_usage = session_downloaded + session_uploaded

                # Update UI
                self.download_card.value_label.configure(text=self.format_speed(speed_recv))
                self.upload_card.value_label.configure(text=self.format_speed(speed_sent))
                self.download_total_card.value_label.configure(text=self.format_bytes(session_downloaded))
                self.upload_total_card.value_label.configure(text=self.format_bytes(session_uploaded))
                self.usage_total_card.value_label.configure(text=self.format_bytes(total_usage))

                # Reset for next delta
                self.last_received = current_received
                self.last_sent = current_sent
                self.last_time = current_time

        except Exception as e:
            print(f"Error updating stats: {e}")

        # Schedule next update
        self.after(1000, self.update_network_stats)

if __name__ == "__main__":
    app = NetworkMonitorApp()
    app.mainloop()
