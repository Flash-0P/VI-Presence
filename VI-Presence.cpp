// VI-Presence: GTA VI mod that shows GTA VI Rich Presence on Discord.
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
// Line 1 is the game name. Line 2 is what you're doing, line 3 is who you're playing.
static const char* MenuText      = "In the main menu";   // line 2 before you're in the game world
static const char* MissionFormat = "Mission: %s";        // line 2; %s = mission title
static const char* MissionText   = "On a mission";       // line 2, mission running but its name isn't known
static const char* ExploringText = "Exploring Leonida";      // line 2 in free roam, on foot
static const char* DrivingText   = "Driving through Leonida"; // in a car, bike or other land vehicle
static const char* FlyingText    = "Flying through Leonida";  // in a plane, helicopter or blimp
static const char* SailingText   = "Sailing through Leonida"; // in a boat or canoe
static const char* WantedFormat  = "%s \xC2\xB7 %s";    // line 3 while wanted: who, then the stars (U+00B7 middle dot)
static const char* StarText      = "\xE2\x98\x85";       // one wanted star (U+2605)
static const char* JasonText     = "Playing as Jason";   // line 3
static const char* LuciaText     = "Playing as Lucia";
static const DWORD PollMs        = 2000;  // how often the game is checked for changes
static const DWORD RefreshMs     = 15000; // resend at least this often; also reconnects after a Discord restart
// ------------------

// ---- game memory (only for this exact game build; other builds get the basic presence) ----
static const DWORD GameImageSize    = 184995840;  // game_scarlett_master.exe 1.0.2.1
static const DWORD GameTimestamp    = 0x6AF783D4;
static const DWORD PartnerGetterRva = 0x045174B0; // PLAYER::_GET_PARTNER_PLAYER_CHARACTER_HASH: mov rax,[rip+d]; test rax,rax; je; mov eax,[rax+138h]; ret
static const DWORD MissionSetterRva = 0x03E95DE0; // SET_MISSION_FLAG setter: cmp [rip+d],cl; je +6; mov [rip+d],cl; ret
static const DWORD JasonHash = 0x072B3FF4, LuciaHash = 0xD058819F; // persChar hashes
static const DWORD ThreadArrayRva = 0x09DF7858; // GtaThread** (u16 count at +8); walked by the thread iterator at 0x01CD35B0
static const DWORD PlayerPedRva   = 0x0AB56E38; // CPed* of the local player (read by 0x004B0330, behind PLAYER_PED_ID)
// Entity components: an entity's id (+0x9C) picks a row; row*stride+column gives a u16 slot in an index table, and the
// slot picks an entry in that column's array (base/stride in the tables object). Same reads as 0x04F68B80 / 0x04DD7540.
static const DWORD CompStrideRva = 0x0ABBEECC, CompIndexRva = 0x0ABBEED8, CompTablesRva = 0x0ABBEEE8;
static const DWORD VehicleColumn = 0x47, VehicleTable = 0x470; // ped's vehicle link: +0x10 bit 0x20 = in a vehicle, +0x898 = CVehicle*
static const DWORD WantedColumn  = 0x4A, WantedTable  = 0x4A0; // ped's law data: +0x5F2C = wanted level 0..6 (GET_PLAYER_WANTED_LEVEL)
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

// The component entry of an entity for one column, or nullptr.
static BYTE* Component(BYTE* entity, DWORD column, DWORD table)
{
    DWORD id = 0, stride = 0; WORD slot = 0xFFFF; BYTE *index = nullptr, *tables = nullptr; UINT64 base = 0, size = 0;
    if (!SafeCopy(&id, entity + 0x9C, 4) || (id & 0x3E0000) != 0x60000) return nullptr;
    if (!SafeCopy(&stride, gameBase + CompStrideRva, 4) || !SafeCopy(&index, gameBase + CompIndexRva, 8) || !index ||
        !SafeCopy(&slot, index + ((UINT64)(id & 0x1FFFF) * stride + column) * 2, 2) || slot == 0xFFFF ||
        !SafeCopy(&tables, gameBase + CompTablesRva, 8) || !tables ||
        !SafeCopy(&base, tables + table, 8) || !SafeCopy(&size, tables + table + 8, 8) || !base) return nullptr;
    return (BYTE*)(base + slot * size);
}

enum class Travel { Foot, Drive, Fly, Sail };
struct Player { Travel travel; int wanted; };

static Player ReadPlayer()
{
    Player pl{};
    BYTE* ped = nullptr;
    if (!SafeCopy(&ped, gameBase + PlayerPedRva, 8) || !ped) return pl;
    if (BYTE* link = Component(ped, VehicleColumn, VehicleTable))
    {
        BYTE flags = 0; BYTE* vehicle = nullptr;
        if (SafeCopy(&flags, link + 0x10, 1) && (flags & 0x20) && SafeCopy(&vehicle, link + 0x898, 8) && vehicle)
        {
            BYTE type = 0;  // CVehicle +0xFA: 1 plane, 5 heli, 6 blimp, 9..11 boats (what IS_PED_IN_ANY_BOAT reads)
            SafeCopy(&type, vehicle + 0xFA, 1);
            pl.travel = type == 1 || type == 5 || type == 6 ? Travel::Fly : type >= 9 && type <= 11 ? Travel::Sail : Travel::Drive;
        }
    }
    if (BYTE* law = Component(ped, WantedColumn, WantedTable))
        if (!SafeCopy(&pl.wanted, law + 0x5F2C, 4) || pl.wanted < 0 || pl.wanted > 6) pl.wanted = 0;
    return pl;
}

// details = line 2 (doing), state = line 3 (who).
struct Presence { std::string details, state; const char* image; const char* imageText; };

static Presence Read()
{
    char who = gameBase ? Character() : 0;
    if (!who) return { MenuText, "", "", "" }; // no protagonist yet = main menu (or a loading screen)
    Presence p{ "", who == 'J' ? JasonText : LuciaText, who == 'J' ? JasonImage : LuciaImage, who == 'J' ? JasonName : LuciaName };
    Player pl = ReadPlayer();
    p.details = pl.travel == Travel::Fly ? FlyingText : pl.travel == Travel::Sail ? SailingText : pl.travel == Travel::Drive ? DrivingText : ExploringText;
    if (pl.wanted > 0)
    {
        std::string stars; for (int i = 0; i < pl.wanted; i++) stars += StarText;
        char b[256]; snprintf(b, sizeof b, WantedFormat, p.state.c_str(), stars.c_str()); p.state = b;
    }
    BYTE onMission = 0;
    if (missionFlag && SafeCopy(&onMission, missionFlag, 1) && onMission)
    {
        const char* name = MissionName();
        if (*name) { char b[256]; snprintf(b, sizeof b, MissionFormat, name); p.details = b; }
        else p.details = MissionText;
    }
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
    if (Joaat("WORLD") != 0x9099ABE4) Log("BUG: joaat self-check failed, mission names won't match");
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
