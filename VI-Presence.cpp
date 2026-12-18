// VI-Presence: GTA VI mod that shows GTA VI Rich Presence on Discord.
// Drop VI-Presence.dll into the "mods" folder beside vodka.exe. Edit settings below, then run build.bat.
// Game memory layout (GTA VI 1.0.2.1) comes from VISE research (MIT): https://github.com/letilav0/VISE
#include <windows.h>
#include <string>
#include <cstdio>

// ---- fixed settings ----
static const char* AppId         = "1445160676522856458"; // Discord app "Grand Theft Auto VI" (name + icon)
static const char* Name          = "Grand Theft Auto VI (PC)"; // Discord may ignore this and show the app name
static const char* LargeImage    = "https://cdn.discordapp.com/app-icons/1445160676522856458/251322eb2a778edc62ecce8d791e3701.png?size=512";
static const char* LargeText     = "Grand Theft Auto VI";
static const char* JasonImage    = "https://raw.githubusercontent.com/IkBrian/VI-Presence/main/images/jason.png"; // bottom-right badge while playing Jason: https:// URL of a jpg/png, "" = none
static const char* LuciaImage    = "https://raw.githubusercontent.com/IkBrian/VI-Presence/main/images/lucia.png"; // same, for Lucia
static const char* JasonName     = "Jason Duval";        // badge hover text
static const char* LuciaName     = "Lucia Caminos";
static const DWORD PollMs        = 2000;  // how often the game is checked for changes
static const DWORD RefreshMs     = 15000; // resend at least this often; also reconnects after a Discord restart
static const DWORD ClockMs       = 5000;  // the in-game clock moves ~1 minute per 2 s: resend it at most this often (Discord allows ~5 per 20 s)
// ------------------

// ---- player settings: VI-Presence.ini next to the DLL, written with these defaults on first run ----
// Each entry: ini key, the value in use, default, help line written above it in the ini.
struct Setting { const char* section; const char* key; std::string value; const char* def; const char* help; };
static Setting Settings[] = {
    { "Lines", "Line2", "", "activity",
        "What line 2 and line 3 of your Discord status show. Pick one or more of these parts, joined with +\r\n"
        ";\r\n"
        ";   activity    Exploring / Driving / Flying / Sailing through Leonida, or the mission you're on\r\n"
        ";   character   Playing as Jason / Playing as Lucia\r\n"
        ";   stars       your wanted stars, e.g. \xE2\x98\x85\xE2\x98\x85\xE2\x98\x85 (shows nothing while you're not wanted)\r\n"
        ";   time        the in-game clock, e.g. 14:05 (see TimeFormat below)\r\n"
        ";   weather     the weather, e.g. Sunny or Thunderstorm\r\n"
        ";   your text   anything else is shown exactly as you type it\r\n"
        ";\r\n"
        "; Examples:\r\n"
        ";   Line3=character             Playing as Lucia (wanted stars hidden)\r\n"
        ";   Line3=time+weather          14:05 \xC2\xB7 Sunny\r\n"
        ";   Line2=activity+time         Driving through Leonida \xC2\xB7 14:05\r\n"
        ";   Line3=Cruising with the crew\r\n"
        ";   Line3=                      (nothing after =) hides the line\r\n"
        ";\r\n"
        "; Line 2 (default: activity)" },
    { "Lines", "Line3", "", "character+stars", "Line 3 (default: character+stars)" },
    { "Lines", "Separator", "", " \xC2\xB7 ", "Put between joined parts (a middle dot by default)." },
    { "Lines", "TimeFormat", "", "24h", "How 'time' shows the in-game clock: 24h (14:05) or 12h (2:05 PM)." },
    { "Text", "MenuText", "", "In the main menu", "Line 2 before you're in the game world." },
    { "Text", "MissionFormat", "", "Mission: %s", "activity while on a known mission; %s is the mission name." },
    { "Text", "MissionText", "", "On a mission", "activity while on a mission whose name isn't known." },
    { "Text", "ExploringText", "", "Exploring Leonida", "activity on foot." },
    { "Text", "DrivingText", "", "Driving through Leonida", "activity in a car, bike or other land vehicle." },
    { "Text", "FlyingText", "", "Flying through Leonida", "activity in a plane, helicopter or blimp." },
    { "Text", "SailingText", "", "Sailing through Leonida", "activity in a boat or canoe." },
    { "Text", "JasonText", "", "Playing as Jason", "character while playing Jason." },
    { "Text", "LuciaText", "", "Playing as Lucia", "character while playing Lucia." },
    { "Text", "StarText", "", "\xE2\x98\x85", "stars: shown once per wanted star." },
    { "Buttons", "Button1Label", "", "Get VI-Presence", "Up to 2 buttons on your card (others see them, you don't). Label up to 32 characters, URL must start with https://.\r\n; To remove the Get VI-Presence button, empty its label: Button1Label=" },
    { "Buttons", "Button1Url", "", "https://github.com/IkBrian/VI-Presence", nullptr },
    { "Buttons", "Button2Label", "", "", nullptr },
    { "Buttons", "Button2Url", "", "", nullptr },
};
static const std::string& Get(const char* key)
{
    for (auto& s : Settings) if (!strcmp(s.key, key)) return s.value;
    static const std::string none; return none;
}
// Weather type hashes the game uses, with display names. Unknown ones are logged so they can be added here.
static const char* WeatherNames[][2] = {
    { "EXTRASUNNY", "Sunny" }, { "CLEAR", "Clear skies" }, { "CLOUDS", "Cloudy" }, { "OVERCAST", "Overcast" },
    { "SMOG", "Smoggy" }, { "FOGGY", "Foggy" }, { "CLEARING", "Clearing up" }, { "RAIN", "Rainy" },
    { "THUNDER", "Thunderstorm" }, { "HAIL", "Hail" }, { "SNOW", "Snowy" }, { "HURRICANE", "Hurricane" },
    { "STORM", "Stormy" }, { "DRIZZLE", "Drizzle" }, { "WINDY", "Windy" }, { "HAZE", "Hazy" }, { "HUMID", "Humid" },
};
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
static const DWORD ClockHoursRva   = 0x03CE3130; // behind GET_CLOCK_HOURS: mov eax,[rip+d]; ret
static const DWORD ClockMinutesRva = 0x03CE3120; // behind GET_CLOCK_MINUTES: same shape
static const DWORD WeatherStateRva = 0x03EAF0F0; // behind GET_CURR_WEATHER_STATE: prev index, type table (stride 0x38, +0 hash), next index, blend
static const DWORD WeatherFindRva  = 0x01CD5210; // CWeather::FindWeatherTypeIndex: at +0x28 mov edx,[rip+d] = weather type count
static BYTE* gameBase;
static BYTE* partnerMgrPtr; // address of the g_PlayerStoryMgr pointer
static BYTE* missionFlag;   // u8, non-zero while a mission runs
static BYTE *clockHours, *clockMinutes;                                    // i32 each
static BYTE *weatherPrev, *weatherNext, *weatherBlend, *weatherTable, *weatherCount; // u32, u32, f32, ptr, u32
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
    auto rip = [](BYTE* at, int dispOffset, int instrEnd) { int d; memcpy(&d, at + dispOffset, 4); return at + instrEnd + d; };
    BYTE* h = base + ClockHoursRva; BYTE* m = base + ClockMinutesRva;
    BYTE ch[7], cm[7];
    if (SafeCopy(ch, h, 7) && SafeCopy(cm, m, 7) && ch[0] == 0x8B && ch[1] == 0x05 && ch[6] == 0xC3 &&
        cm[0] == 0x8B && cm[1] == 0x05 && cm[6] == 0xC3)
    {
        clockHours = rip(h, 2, 6); clockMinutes = rip(m, 2, 6);
    }
    static const BYTE weatherCode[53] = { 0x8B,0x05,0,0,0,0, 0x4C,0x8B,0x0D,0,0,0,0, 0x48,0x6B,0xC0,0x38, 0x41,0x8B,0x04,0x01, 0x89,0x01,
        0x8B,0x05,0,0,0,0, 0x48,0x6B,0xC0,0x38, 0x41,0x8B,0x04,0x01, 0x89,0x02, 0xC5,0xFA,0x10,0x05,0,0,0,0, 0xC4,0xC1,0x7A,0x11,0x00, 0xC3 };
    static const int weatherDisp[] = { 2, 9, 25, 43 };  // where the 4 rip offsets sit; they differ per build, the rest must match
    BYTE w[53], f[6]; BYTE* ws = base + WeatherStateRva; BYTE* wf = base + WeatherFindRva + 0x28;
    bool same = SafeCopy(w, ws, 53) && SafeCopy(f, wf, 6) && f[0] == 0x8B && f[1] == 0x15;
    for (int i = 0; same && i < 53; i++)
    {
        bool disp = false; for (int d : weatherDisp) disp |= i >= d && i < d + 4;
        same = disp || w[i] == weatherCode[i];
    }
    if (same)
    {
        weatherPrev = rip(ws, 2, 6); weatherTable = rip(ws, 9, 13); weatherNext = rip(ws, 25, 29);
        weatherBlend = rip(ws, 43, 47); weatherCount = rip(wf, 2, 6);
    }
    Log(std::string("game found; character ") + (partnerMgrPtr ? "ok" : "NOT matched") + ", mission flag " + (missionFlag ? "ok" : "NOT matched")
        + ", clock " + (clockHours ? "ok" : "NOT matched") + ", weather " + (weatherPrev ? "ok" : "NOT matched"));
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

// "14:05" / "2:05 PM", or "" if the clock can't be read.
static bool clockHidden;  // set while building the clock-free key that decides what counts as a real change
static std::string ClockText()
{
    if (clockHidden) return "";
    int h = -1, m = -1;
    if (!clockHours || !SafeCopy(&h, clockHours, 4) || !SafeCopy(&m, clockMinutes, 4) || h < 0 || h > 23 || m < 0 || m > 59) return "";
    char b[16];
    if (Get("TimeFormat") == "12h") snprintf(b, sizeof b, "%d:%02d %s", h % 12 ? h % 12 : 12, m, h < 12 ? "AM" : "PM");
    else snprintf(b, sizeof b, "%02d:%02d", h, m);
    return b;
}

// Display name of the weather that's mostly showing, or "" if unknown.
static std::string WeatherText()
{
    DWORD prev = 0, next = 0, count = 0, hash = 0; float blend = 0; BYTE* table = nullptr;
    if (!weatherPrev || !SafeCopy(&prev, weatherPrev, 4) || !SafeCopy(&next, weatherNext, 4) || !SafeCopy(&blend, weatherBlend, 4) ||
        !SafeCopy(&count, weatherCount, 4) || !SafeCopy(&table, weatherTable, 8) || !table) return "";
    DWORD idx = blend >= 0.5f ? next : prev;  // blend goes 0..1 from prev to next
    if (idx >= count || count > 256 || !SafeCopy(&hash, table + idx * 0x38, 4)) return "";
    static bool listed;  // once per game: every weather type the game loaded, so unknown ones can be named
    if (!listed)
    {
        listed = true; std::string all; char b[16];
        for (DWORD i = 0, h = 0; i < count; i++) if (SafeCopy(&h, table + i * 0x38, 4)) { snprintf(b, sizeof b, " 0x%08X", h); all += b; }
        Log("weather types:" + all);
    }
    for (auto& w : WeatherNames) if (Joaat(w[0]) == hash) return w[1];
    static DWORD loggedHash;
    if (hash != loggedHash) { loggedHash = hash; char b[64]; snprintf(b, sizeof b, "unknown weather hash 0x%08X", hash); Log(b); }
    return "";
}

// Builds one line from a setting like "character+stars": known parts are filled in, anything else is shown as typed.
static std::string BuildLine(const std::string& spec, const std::string& activity, const std::string& character, int wanted)
{
    std::string out, part;
    for (size_t i = 0; i <= spec.size(); i++)
    {
        if (i < spec.size() && spec[i] != '+') { part += spec[i]; continue; }
        while (!part.empty() && part.back() == ' ') part.pop_back();   // allow "character + stars"
        while (!part.empty() && part[0] == ' ') part.erase(0, 1);
        std::string k = part; for (char& c : k) if (c >= 'A' && c <= 'Z') c += 32;
        std::string text = k == "activity" ? activity : k == "character" ? character : k == "time" ? ClockText()
            : k == "weather" ? WeatherText() : part;
        if (k == "stars") { text.clear(); for (int s = 0; s < wanted; s++) text += Get("StarText"); }
        if (!text.empty()) out += (out.empty() ? "" : Get("Separator")) + text;
        part.clear();
    }
    return out;
}

// details = line 2, state = line 3.
struct Presence { std::string details, state; const char* image; const char* imageText; std::string key; };  // key: the lines without the clock

static Presence Read()
{
    char who = gameBase ? Character() : 0;
    if (!who) return { Get("MenuText"), "", "", "", Get("MenuText") }; // no protagonist yet = main menu (or a loading screen)
    Player pl = ReadPlayer();
    std::string activity = Get(pl.travel == Travel::Fly ? "FlyingText" : pl.travel == Travel::Sail ? "SailingText"
        : pl.travel == Travel::Drive ? "DrivingText" : "ExploringText");
    BYTE onMission = 0;
    if (missionFlag && SafeCopy(&onMission, missionFlag, 1) && onMission)
    {
        const char* name = MissionName();
        activity = Get(*name ? "MissionFormat" : "MissionText");
        size_t at = activity.find("%s");  // not snprintf: the format comes from the player's ini
        if (*name && at != std::string::npos) activity.replace(at, 2, name);
    }
    const std::string& character = Get(who == 'J' ? "JasonText" : "LuciaText");
    Presence p{ BuildLine(Get("Line2"), activity, character, pl.wanted), BuildLine(Get("Line3"), activity, character, pl.wanted),
                who == 'J' ? JasonImage : LuciaImage, who == 'J' ? JasonName : LuciaName };
    clockHidden = true;
    p.key = BuildLine(Get("Line2"), activity, character, pl.wanted) + " | " + BuildLine(Get("Line3"), activity, character, pl.wanted);
    clockHidden = false;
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

// Text is JSON-escaped: it can come from the player's ini.
static void Field(std::string& s, const char* key, const char* value)
{
    if (!*value) return;
    s += std::string(",\"") + key + "\":\"";
    for (const char* c = value; *c; c++)
        if (*c == '"' || *c == '\\') { s += '\\'; s += *c; }
        else if ((BYTE)*c < 0x20) s += ' ';
        else s += *c;
    s += '"';
}

// Discord rejects the whole status if a line is under 2 or over 128 bytes: drop short ones, cut long ones on a UTF-8 boundary.
static std::string Clip(std::string s, size_t max = 128)
{
    if (s.size() < 2) return "";
    if (s.size() > max) { size_t n = max; while (n && ((BYTE)s[n] & 0xC0) == 0x80) n--; s.resize(n); }
    return s;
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
    Field(activity, "details", Clip(p.details).c_str());
    Field(activity, "state", Clip(p.state).c_str());
    std::string buttons;
    for (const char* n : { "1", "2" })
    {
        std::string label = Clip(Get((std::string("Button") + n + "Label").c_str()), 32);
        const std::string& url = Get((std::string("Button") + n + "Url").c_str());
        if (label.empty() || url.compare(0, 8, "https://") || url.size() > 512) continue;
        std::string b; Field(b, "label", label.c_str()); Field(b, "url", url.c_str());
        buttons += ",{" + b.substr(1) + "}";
    }
    if (!buttons.empty()) activity += ",\"buttons\":[" + buttons.substr(1) + "]";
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

// Reads VI-Presence.ini (beside the DLL); writes it with the defaults first if it doesn't exist.
static char path[MAX_PATH];   // the ini
static FILETIME iniTime;      // its last-write time when it was read, to notice saves
static void LoadSettings()
{
    strcpy_s(path, logPath);
    strcpy_s(strrchr(path, '.'), 5, ".ini");
    if (GetFileAttributesA(path) == INVALID_FILE_ATTRIBUTES)
    {
        // First line is a comment, so a UTF-8 BOM added by an editor can't break the first [section].
        std::string ini = "; VI-Presence settings. Changes apply a few seconds after you save this file.\r\n", section;
        for (auto& s : Settings)
        {
            if (section != s.section) { section = s.section; ini += "\r\n[" + section + "]\r\n"; }
            if (s.help) ini += std::string("; ") + s.help + "\r\n";
            std::string v = s.def;  // quoted when it starts or ends with a space, which Windows would trim otherwise
            ini += std::string(s.key) + "=" + (!v.empty() && (v[0] == ' ' || v.back() == ' ') ? "\"" + v + "\"" : v) + "\r\n";
        }
        HANDLE f = CreateFileA(path, GENERIC_WRITE, 0, nullptr, CREATE_NEW, 0, nullptr);
        DWORD n; if (f != INVALID_HANDLE_VALUE) { WriteFile(f, ini.data(), (DWORD)ini.size(), &n, nullptr); CloseHandle(f); Log("wrote default settings"); }
    }
    for (auto& s : Settings)
    {
        char b[1024];
        GetPrivateProfileStringA(s.section, s.key, s.def, b, sizeof b, path);
        s.value = b;
    }
    WIN32_FILE_ATTRIBUTE_DATA a; if (GetFileAttributesExA(path, GetFileExInfoStandard, &a)) iniTime = a.ftLastWriteTime;
    Log("settings: Line2=" + Get("Line2") + ", Line3=" + Get("Line3"));
}

static DWORD WINAPI Run(LPVOID)
{
    Log("started");
    LoadSettings();
    if (Joaat("WORLD") != 0x9099ABE4) Log("BUG: joaat self-check failed, mission names won't match");
    {   // self-check of the line builder and JSON/Discord text handling
        std::string sep = Get("Separator"), st = Get("StarText"), j;
        Field(j, "k", "a\"b\\c\n");
        bool ok = BuildLine(" Activity + stars+Hi there ", "Driving", "Lucia", 2) == "Driving" + sep + st + st + sep + "Hi there"
            && BuildLine("stars", "x", "y", 0).empty() && BuildLine("", "x", "y", 3).empty()
            && Clip("x").empty() && Clip(std::string(130, 'a')).size() == 128 && Clip("ab\xE2\x98\x85\xE2\x98\x85", 3) == "ab" && Clip("ab\xE2\x98\x85\xE2\x98\x85", 6) == "ab\xE2\x98\x85"
            && j == ",\"k\":\"a\\\"b\\\\c \"";
        Log(ok ? "self-check ok" : "BUG: line builder self-check failed");
    }
    long long start = ProcessStartUnixMs();
    std::string shown = "\n", shownKey = shown; // impossible values, so the first pass always sends
    DWORD lastSend = 0;
    for (;;)
    {
        if (!gameBase && (gameBase = FindGame())) ResolveGame(gameBase);
        WIN32_FILE_ATTRIBUTE_DATA a;
        if (GetFileAttributesExA(path, GetFileExInfoStandard, &a) && CompareFileTime(&a.ftLastWriteTime, &iniTime))
        {
            Log("settings file saved, reloading");
            LoadSettings();
            shownKey = "\n";  // resend now, even if the lines didn't change (e.g. only a button did)
        }
        Presence p = Read();
        std::string now = p.details + " | " + p.state;
        DWORD since = GetTickCount() - lastSend;
        if (p.key != shownKey || (now != shown && since >= ClockMs) || since >= RefreshMs)
        {
            if (pipe == INVALID_HANDLE_VALUE) Connect();
            if (pipe != INVALID_HANDLE_VALUE && SendActivity(start, p))
            {
                if (p.key != shownKey) Log("presence: " + now);  // clock-only changes aren't logged
                shown = now; shownKey = p.key;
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
