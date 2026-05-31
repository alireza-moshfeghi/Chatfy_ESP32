<div align="center">

  # 💬 ChatRoom – Local WiFi Chat System for Public Spaces

  **An ESP32-based chat room middleware that creates a local messaging network for crowded places like coffee shops, universities, and public gatherings**

  ![ESP32](https://img.shields.io/badge/Platform-ESP32-blue)
  ![License](https://img.shields.io/badge/License-MIT-green)
  ![Chat](https://img.shields.io/badge/Category-Chat%20System-orange)
  ![WiFi](https://img.shields.io/badge/Network-Local%20Chat-purple)
</div>

## 📸 System Preview

<div align="center">
  <table>
    <tr>
      <td align="center"><img src="image1.jpg" alt="Chat Interface"></td>
      <td align="center"><img src="image2.jpg" alt="Admin Panel"></tr>
    </tr>
  </table>
</div>

## 🧠 Overview

**ChatRoom** is a local chat room middleware built on the **ESP32** platform.  
It creates a decentralized messaging network that allows people in crowded public spaces — such as coffee shops, universities, libraries, or conferences — to communicate with each other without needing an internet connection.

The ESP32 acts as a local web server, providing a chat interface accessible to anyone connected to its WiFi access point.

---

## 💬 Key Features

- 📶 **Local WiFi-based chat room** – No internet required  
- 👥 **Multi-user support** – Everyone connected can participate  
- ⌨️ **"User is typing..." indicator** – See when others are writing  
- 🛡️ **Admin message deletion** – Moderators can remove inappropriate messages  
- 🔐 **Password-protected room** – Control who can join  
- 🌐 **Dual-mode operation**:
  - Access Point mode (standalone)  
  - Station mode (connect to existing home/office WiFi)  
- 📱 **Mobile-friendly web interface** – Works on any browser  
- 💾 **Persistent message storage** – Messages remain until cleared by admin  
- 👤 **User identification** – Participants can set display names  

---

## 🧩 Hardware Requirements

| Component | Description |
|-----------|-------------|
| **ESP32** | Main microcontroller (any variant) |
| **Power Supply** | USB cable or 5V battery pack |

*No additional sensors or modules required — the ESP32 alone is sufficient!*

---

## ⚙️ Installation & Setup

1. **Clone or download** this repository:
   \`\`\`bash
   git clone https://github.com/yourusername/ChatRoom_ESP32.git
   \`\`\`
2. **Open the project** in **Arduino IDE** or **PlatformIO**.  
3. **Configure the following parameters** in the source code:
   - WiFi credentials for Station mode (optional)
   - Admin password
   - Chat room password (optional)
4. **Upload the firmware** to your **ESP32** board.  
5. **Power on your module** — ChatRoom will start automatically.

---

## 🚀 Usage & Configuration

After powering on, ChatRoom creates its own **Wi-Fi Access Point (AP)**.

### 🔹 Step 1 – Connect to the Access Point
- **SSID:** \`Chat Room\`  
- **Password:** *(No password — open network!)*

> ℹ️ **Note:** The access point is an **open network** with no password, so anyone can connect easily. No need to ask for WiFi credentials!

### 🔹 Step 2 – Access the Chat Dashboard
1. Open your browser and go to:  
   👉 **http://192.168.4.1**  
2. You'll see the **ChatRoom interface**, showing:
   - Live chat messages
   - List of active users
   - "User is typing..." status

### 🔹 Step 3 – Join the Chat
- Enter your **display name**  
- If a password is set, enter the **room password**  
- Start messaging with everyone in the space!

### 🔹 Step 4 – Admin Panel Access
To delete messages, manage users, or change settings:
- Click on **Settings** or **Admin Panel**  
- Use the following default credentials:
  - **Username:** \`admin\`
  - **Password:** \`admin\`

> ⚠️ **Important Security Note:**  
> For better security, **change your password after your first login** to prevent unauthorized access. You can do this from the Settings menu.

---

## 🌐 Station Mode (Connect to Existing WiFi)

Instead of using its own access point, ChatRoom can join an existing WiFi network (home, office, or coffee shop WiFi):

1. Access the ESP32's AP mode first (\`Chat Room\` network)
2. Go to **Settings → WiFi Configuration**
3. Enter your **existing WiFi SSID and password**
4. The ESP32 will restart and connect to your network
5. Check the Serial Monitor or DHCP list for the new IP address
6. Access the chat at that IP address from any device on the same network

---

## 🔧 Configuration Options

Inside the **ChatRoom Web Interface**, you can:
- 🔐 Set or change the **room password**
- 👑 Change the **admin username and password**
- 🗑️ **Delete individual messages** or **clear entire chat history**
- 📝 Set **banned words** filter
- 👥 **Kick users** by name
- 🌐 Switch between **AP mode** and **Station mode**
- 💾 **Backup/restore** chat settings

---

## 📱 Access from Any Device

| Device | How to Connect |
|--------|----------------|
| **Smartphone** | Join \`Chat Room\` WiFi (open network) → Open browser → \`http://192.168.4.1\` |
| **Laptop** | Join \`Chat Room\` WiFi → Open browser → \`http://192.168.4.1\` |
| **Tablet** | Same as smartphone |
| **Multiple ESP32s** | Each creates its own separate chat room |

---

## 🎯 Use Cases

- ☕ **Coffee shops** – Customers can chat without exchanging numbers  
- 🏫 **Universities** – Students discuss lectures, share notes locally  
- 📚 **Libraries** – Quiet communication without talking  
- 🎪 **Conferences/Events** – Attendees network and ask questions  
- 🚇 **Public transport** – Temporary chat during commutes  
- 🏕️ **Remote areas** – No internet? No problem!  

---

## 🔐 Security Notes

- The access point \`Chat Room\` is an **open network** (no WiFi password) for easy connectivity  
- Default admin credentials (\`admin / admin\`) are for **first-time setup only**  
- ⚠️ **Always change the admin password after first login**  
- Room passwords are optional but recommended for private events  
- Messages are **not encrypted** — use for public/non-sensitive conversations only  
- Keep your firmware **up-to-date**

---

## ⚠️ Disclaimer

This project is intended **for educational, testing, and public space entertainment purposes only**.  
It is **not encrypted** and should not be used for sharing sensitive or private information.  
The creator is not responsible for any misuse of this system.

---

## 🧾 License

This project is licensed under the **MIT License**.  
You are free to use, modify, and distribute this software with proper credit to the author.

---

## 🤝 Contributing

Contributions are welcome! Feel free to:
- Report bugs
- Suggest new features
- Submit pull requests

---

<div align="center">
  💬 Built with ❤️ using ESP32 —  
  Connecting people, one coffee shop at a time.
</div>
