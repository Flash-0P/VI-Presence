// VI-Presence: VODKA mod that shows GTA VI Rich Presence on Discord.
// Drop VI-Presence.dll into the "mods" folder beside vodka.exe. Edit settings below, then run build.bat.
// Game memory layout (GTA VI 1.0.2.1) comes from VISE research (MIT): https://github.com/letilav0/VISE
#include <windows.h>
#include <string>
#include <cstdio>

// ---- settings ----
// shortcut: values are put into JSON without escaping, so don't use " or \ in them.
static const char* AppId         = "1445160676522856458"; // Discord app "Grand Theft Auto VI" (name + icon)
static const char* Name          = "Grand Theft Auto VI (PC)"; // Discord may ignore this and show the app name
static const char* LargeImage    = "https://cdn.discordapp.com/app-icons/1445160676522856458/251322eb2a778edc62ecce8d791e3701.png?size=512";
static const char* LargeText     = "Grand Theft Auto VI";
static const char* JasonImage    = "https://raw.githubusercontent.com/IkBrian/VI-Presence/main/images/jason.png"; // bottom-right badge while playing Jason: https:// URL of a jpg/png, "" = none
static const char* LuciaImage    = "https://raw.githubusercontent.com/IkBrian/VI-Presence/main/images/lucia.png"; // same, for Lucia
static const char* JasonName     = "Jason Duval";        // badge hover text
static const char* LuciaName     = "Lucia Caminos";
static const char* MenuText      = "In the main menu";   // shown before you're in the game world
static const char* JasonText     = "Playing as Jason";   // first line
static const char* LuciaText     = "Playing as Lucia";
static const char* MissionFormat = "Mission: %s";        // second line; %s = mission title
static const char* MissionText   = "On a mission";       // mission running but its name isn't known
static const char* ExploringFormat = "Exploring %s";     // %s = city, or DefaultPlace
static const char* DefaultPlace  = "Leonida";
// Minimap zone names to try (the game only stores their joaat hash). Unknown zone hashes are logged.
static const char* Places[][2] = {
    {"vice", "Vice City"}, {"vice_city", "Vice City"}, {"vicecity", "Vice City"},
    {"keys", "the Leonida Keys"}, {"leonida_keys", "the Leonida Keys"},
    {"gellhorn", "Port Gellhorn"}, {"port_gellhorn", "Port Gellhorn"},
    {"grassrivers", "Grassrivers"}, {"grass_rivers", "Grassrivers"},
    {"ambrosia", "Ambrosia"}, {"kalaga", "Mount Kalaga"}, {"mount_kalaga", "Mount Kalaga"},
};
static const DWORD PollMs        = 2000;  // how often the game is checked for changes
static const DWORD RefreshMs     = 15000; // resend at least this often; also reconnects after a Discord restart
// ------------------

// ---- game memory (only for this exact game build; other builds get the basic presence) ----
static const DWORD GameImageSize    = 184995840;  // game_scarlett_master.exe 1.0.2.1
static const DWORD GameTimestamp    = 0x6AF783D4;
static const DWORD PartnerGetterRva = 0x045174B0; // PLAYER::_GET_PARTNER_PLAYER_CHARACTER_HASH: mov rax,[rip+d]; test rax,rax; je; mov eax,[rax+138h]; ret
static const DWORD MissionSetterRva = 0x03E95DE0; // SET_MISSION_FLAG setter: cmp [rip+d],cl; je +6; mov [rip+d],cl; ret
static const DWORD JasonHash = 0x072B3FF4, LuciaHash = 0xD058819F; // persChar hashes
static const DWORD MinimapMgrRva  = 0x074FC260; // g_minimapMgr pointer; current zone joaat at +0x490 (getter 0x00B83FC0)
static const DWORD ThreadArrayRva = 0x09DF7858; // GtaThread** (u16 count at +8); walked by the thread iterator at 0x01CD35B0
static const DWORD WorldHash = 0x9099ABE4;      // joaat("world"), the minimap's "no zone" value
static BYTE* gameBase;
static BYTE* partnerMgrPtr; // address of the g_PlayerStoryMgr pointer
static BYTE* missionFlag;   // u8, non-zero while a mission runs
#include "missions.h"
// ------------------

static HANDLE pipe = INVALID_HANDLE_VALUE;
static char logPath[MAX_PATH];
static int nonce;

static void Log(const std::string& msg)
{
    HANDLE f = CreateFileA(logPath, FILE_APPEND_DATA, FILE_SHARE_READ, nullptr, OPEN_ALWAYS, 0, nullptr);
    if (f == INVALID_HANDLE_VALUE) return;
    SYSTEMTIME t; GetLocalTime(&t);
    char stamp[32]; snprintf(stamp, sizeof stamp, "%02d:%02d:%02d ", t.wHour, t.wMinute, t.wSecond);
    std::string line = stamp + msg + "\r\n";
    DWORD n; WriteFile(f, line.data(), (DWORD)line.size(), &n, nullptr);
    CloseHandle(f);
}

// ---------- game reading: read-only, every read guarded so a bad address can't crash the game ----------

static bool SafeCopy(void* dst, const void* src, size_t n)
{
    __try { memcpy(dst, src, n); return true; }
    __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}

// The runner maps the game exe into its own memory; find it by its PE header (same check VISE uses).
static BYTE* FindGame()
{
    MEMORY_BASIC_INFORMATION m;
    for (BYTE* a = nullptr; VirtualQuery(a, &m, sizeof m) == sizeof m; a = (BYTE*)m.BaseAddress + m.RegionSize)
    {
        if (m.State != MEM_COMMIT || (m.Protect & (PAGE_GUARD | PAGE_NOACCESS)) || m.RegionSize < 0x1000) continue;
        IMAGE_DOS_HEADER dos;
        if (!SafeCopy(&dos, m.BaseAddress, sizeof dos) || dos.e_magic != IMAGE_DOS_SIGNATURE ||
            dos.e_lfanew <= 0 || dos.e_lfanew > 0x800) continue;
        IMAGE_NT_HEADERS64 nt;
        if (SafeCopy(&nt, (BYTE*)m.BaseAddress + dos.e_lfanew, sizeof nt) && nt.Signature == IMAGE_NT_SIGNATURE &&
            nt.FileHeader.TimeDateStamp == GameTimestamp && nt.OptionalHeader.SizeOfImage == GameImageSize)
            return (BYTE*)m.BaseAddress;
    }
    return nullptr;
}

// Take the data addresses from the game's own instructions, only if those instructions are exactly as expected.
static void ResolveGame(BYTE* base)
{
    BYTE c[19]; int d1, d2;
    BYTE* getter = base + PartnerGetterRva;
    if (SafeCopy(c, getter, 19) && c[0] == 0x48 && c[1] == 0x8B && c[2] == 0x05 && c[7] == 0x48 && c[8] == 0x85 &&
        c[9] == 0xC0 && c[12] == 0x8B && c[13] == 0x80 && c[14] == 0x38 && c[15] == 0x01 && c[16] == 0 && c[17] == 0 && c[18] == 0xC3)
    {
        memcpy(&d1, c + 3, 4);
        partnerMgrPtr = getter + 7 + d1;
    }
    BYTE* setter = base + MissionSetterRva;
    if (SafeCopy(c, setter, 15) && c[0] == 0x38 && c[1] == 0x0D && c[6] == 0x74 && c[7] == 0x06 &&
        c[8] == 0x88 && c[9] == 0x0D && c[14] == 0xC3)
    {
        memcpy(&d1, c + 2, 4); memcpy(&d2, c + 10, 4);
        if (setter + 6 + d1 == setter + 14 + d2) missionFlag = setter + 6 + d1;
    }
    Log(std::string("game found; character ") + (partnerMgrPtr ? "ok" : "NOT matched") + ", mission flag " + (missionFlag ? "ok" : "NOT matched"));
}

// The game stores the *partner* protagonist; the one you play is the other one. 'J', 'L' or 0.
static char Character()
{
    BYTE* mgr = nullptr; DWORD partner = 0;
    if (!partnerMgrPtr || !SafeCopy(&mgr, partnerMgrPtr, 8) || !mgr || !SafeCopy(&partner, mgr + 0x138, 4)) return 0;
    return partner == JasonHash ? 'L' : partner == LuciaHash ? 'J' : 0;
}

// Rockstar's string hash (Jenkins one-at-a-time, lowercased).
static DWORD Joaat(const char* s)
{
    DWORD h = 0;
    for (; *s; s++) { h += (BYTE)(*s >= 'A' && *s <= 'Z' ? *s + 32 : *s); h += h << 10; h ^= h >> 6; }
    h += h << 3; h ^= h >> 11; h += h << 15;
    return h;
}

// Title of a running mission script, or "" if none of the known ones runs.
static const char* MissionName()
{
    BYTE* threads = nullptr; WORD count = 0;
    if (!SafeCopy(&threads, gameBase + ThreadArrayRva, 8) || !SafeCopy(&count, gameBase + ThreadArrayRva + 8, 2) || !threads) return "";
    for (WORD i = 0; i < count && i < 2048; i++)
    {
        BYTE* t = nullptr; DWORD hash = 0, id = 0; BYTE state = 7;
        if (!SafeCopy(&t, threads + i * 8, 8) || !t || !SafeCopy(&hash, t + 0x2B8, 4) ||
            !SafeCopy(&state, t + 0x344, 1) || !SafeCopy(&id, t + 0x348, 4) || !id || state >= 4) continue;
        for (auto& m : Missions) if (Joaat(m[0]) == hash) return m[1];
    }
    return "";
}

static std::string Place()
{
    BYTE* mgr = nullptr; DWORD zone = 0;
    if (!SafeCopy(&mgr, gameBase + MinimapMgrRva, 8) || !mgr || !SafeCopy(&zone, mgr + 0x490, 4) || zone == WorldHash) return DefaultPlace;
    for (auto& p : Places) if (Joaat(p[0]) == zone) return p[1];
    static DWORD logged;
    if (zone != logged) { char b[48]; snprintf(b, sizeof b, "unknown minimap zone 0x%08X", zone); Log(b); logged = zone; }
    return DefaultPlace;
}

static std::string Format(const char* fmt, const std::string& value)
{
    char b[256]; snprintf(b, sizeof b, fmt, value.c_str());
    return b;
}

struct Presence { std::string details, state; const char* image; const char* imageText; };

static Presence Read()
{
    char who = gameBase ? Character() : 0;
    if (!who) return { MenuText, "", "", "" }; // no protagonist yet = main menu (or a loading screen)
    Presence p{ who == 'J' ? JasonText : LuciaText, "", who == 'J' ? JasonImage : LuciaImage, who == 'J' ? JasonName : LuciaName };
    BYTE onMission = 0;
    if (missionFlag && SafeCopy(&onMission, missionFlag, 1) && onMission)
    {
        const char* name = MissionName();
        p.state = *name ? Format(MissionFormat, name) : MissionText;
    }
    else if (missionFlag) p.state = Format(ExploringFormat, Place());
    return p;
}

// ---------- Discord IPC ----------

// Frame: int32 opcode, int32 length (little-endian), UTF-8 JSON
static bool Send(int op, const std::string& json)
{
    std::string frame(8, '\0');
    int len = (int)json.size();
    memcpy(&frame[0], &op, 4);
    memcpy(&frame[4], &len, 4);
    frame += json;
    DWORD n;
    return WriteFile(pipe, frame.data(), (DWORD)frame.size(), &n, nullptr) && n == frame.size();
}

static bool ReadExact(void* buf, DWORD size)
{
    for (DWORD got = 0, n; got < size; got += n)
        if (!ReadFile(pipe, (char*)buf + got, size - got, &n, nullptr) || n == 0) return false;
    return true;
}

// Returns the reply body, or "" if the pipe broke or Discord closed it (opcode 2).
static std::string Receive()
{
    int header[2];
    if (!ReadExact(header, 8) || header[1] < 0 || header[1] > 1 << 20) return "";
    std::string body(header[1], '\0');
    if (!ReadExact(&body[0], header[1]) || header[0] == 2) return "";
    return body;
}

static void Disconnect()
{
    if (pipe != INVALID_HANDLE_VALUE) CloseHandle(pipe);
    pipe = INVALID_HANDLE_VALUE;
}

static bool Connect()
{
    for (int i = 0; i < 10; i++)
    {
        std::string name = "\\\\.\\pipe\\discord-ipc-" + std::to_string(i);
        pipe = CreateFileA(name.c_str(), GENERIC_READ | GENERIC_WRITE, 0, nullptr, OPEN_EXISTING, 0, nullptr);
        if (pipe == INVALID_HANDLE_VALUE) continue;
        std::string ready = Send(0, std::string("{\"v\":1,\"client_id\":\"") + AppId + "\"}") ? Receive() : "";
        if (ready.find("\"READY\"") != std::string::npos) { Log("connected to " + name); return true; }
        Log("handshake rejected on " + name + ": " + ready);
        Disconnect();
    }
    return false;
}

static void Field(std::string& s, const char* key, const char* value)
{
    if (*value) s += std::string(",\"") + key + "\":\"" + value + "\"";
}

static bool SendActivity(long long startMs, const Presence& p)
{
    std::string assets;  // each Field adds a leading comma; drop the first one
    Field(assets, "large_image", LargeImage);
    Field(assets, "large_text", LargeText);
    if (*p.image) { Field(assets, "small_image", p.image); Field(assets, "small_text", p.imageText); }
    std::string activity = "{\"type\":0,\"timestamps\":{\"start\":" + std::to_string(startMs) + "}";
    if (!assets.empty()) activity += ",\"assets\":{" + assets.substr(1) + "}";
    Field(activity, "name", Name);
    Field(activity, "details", p.details.c_str());
    Field(activity, "state", p.state.c_str());
    activity += "}";

    std::string msg = "{\"cmd\":\"SET_ACTIVITY\",\"args\":{\"pid\":" + std::to_string(GetCurrentProcessId())
        + ",\"activity\":" + activity + "},\"nonce\":\"" + std::to_string(++nonce) + "\"}";
    std::string reply = Send(1, msg) ? Receive() : "";
    if (reply.empty() || reply.find("\"evt\":\"ERROR\"") != std::string::npos)
    {
        Log("SET_ACTIVITY failed: " + reply);
        return false;
    }
    return true;
}

static long long ProcessStartUnixMs()
{
    FILETIME created, a, b, c;
    GetProcessTimes(GetCurrentProcess(), &created, &a, &b, &c);
    ULARGE_INTEGER t; t.LowPart = created.dwLowDateTime; t.HighPart = created.dwHighDateTime;
    return (long long)((t.QuadPart - 116444736000000000ULL) / 10000); // FILETIME (1601, 100ns) -> unix ms
}

static DWORD WINAPI Run(LPVOID)
{
    Log("started");
    if (Joaat("WORLD") != WorldHash) Log("BUG: joaat self-check failed, zone and mission names won't match");
    long long start = ProcessStartUnixMs();
    std::string shown = "\n"; // impossible value, so the first pass always sends
    DWORD lastSend = 0;
    for (;;)
    {
        if (!gameBase && (gameBase = FindGame())) ResolveGame(gameBase);
        Presence p = Read();
        std::string now = p.details + " | " + p.state;
        if (now != shown || GetTickCount() - lastSend >= RefreshMs)
        {
            if (pipe == INVALID_HANDLE_VALUE) Connect();
            if (pipe != INVALID_HANDLE_VALUE && SendActivity(start, p))
            {
                if (now != shown) Log("presence: " + now);
                shown = now;
            }
            else Disconnect();
            lastSend = GetTickCount();
        }
        Sleep(PollMs);
    }
}

BOOL WINAPI DllMain(HINSTANCE self, DWORD reason, LPVOID)
{
    if (reason == DLL_PROCESS_ATTACH)
    {
        DisableThreadLibraryCalls(self);
        GetModuleFileNameA(self, logPath, MAX_PATH);
        char* slash = strrchr(logPath, '\\') + 1;
        strcpy_s(slash, MAX_PATH - (slash - logPath), "VI-Presence.log");
        CloseHandle(CreateThread(nullptr, 0, Run, nullptr, 0, nullptr));
    }
    return TRUE;
}

// Test without the game: rundll32 VI-Presence.dll,Test [path\to\game_scarlett_master.exe]
// Shows the presence for 2 minutes; with the exe path it also maps the game file to check that FindGame/ResolveGame match.
extern "C" __declspec(dllexport) void CALLBACK Test(HWND, HINSTANCE, LPSTR cmd, int)
{
    if (cmd && *cmd) LoadLibraryExA(cmd, nullptr, DONT_RESOLVE_DLL_REFERENCES);
    Sleep(120000);
}
