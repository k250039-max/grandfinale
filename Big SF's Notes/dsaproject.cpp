// =====================================================================
//  EVENT SCHEDULING SYSTEM  -  C++ (arrays only, NO vectors / maps)
//
//  DSA CONCEPTS USED
//   * Greedy Activity Selection ... batch scheduler (sort by END time,
//                                   best-fit venue assignment)
//   * Interval overlap logic ...... start1 < end2 && start2 < end1
//   * Merge sort (O(n log n)) ..... timelines, agenda, search results
//   * Insertion/Bubble sort ....... venue ranking in analytics
//   * Stack (array) ............... multi-level UNDO
//   * Queue (circular array) ...... WAITLIST (priority-aware promotion)
//   * Direct-address table ........ event id -> array index in O(1)
//   * Linear scan / sweep line .... free-slot finder, conflict finder
//   * File I/O .................... auto save/load, .ics calendar export
//
//  FEATURES
//   - 3 venues, conflict detection that NAMES every clashing event
//   - Smart suggestions: next free slot, other venue, earliest slot
//   - Priority bumping (high priority event relocates lower ones)
//   - Auto venue (best fit), buffer/setup time between events
//   - Recurring events (daily / weekly / monthly)
//   - Edit, delete (single or whole series), undo
//   - Waitlist with automatic promotion when a slot frees up
//   - Day view with timeline bars, week view, month calendar, agenda
//   - Search & filter, free-slot finder
//   - Greedy batch scheduler with a full conflict explanation
//   - Analytics dashboard (utilisation, categories, busiest day)
//   - Reminders / upcoming events
//   - Export to .ics (Google/Outlook/Apple Calendar), auto-save
//
//  Compile:  g++ -std=c++11 -O2 EventScheduler.cpp -o EventScheduler
// =====================================================================
#include <iostream>
#include <fstream>
#include <iomanip>
#include <string>
#include <cstdlib>
#include <ctime>
using namespace std;

// ------------------------------ constants ------------------------------
const int NUM_VENUES = 3;
const int MAX_EVENTS = 5000;
const int MAX_UNDO   = 100;
const int MAX_WAIT   = 500;
const int DAY_START  = 8 * 60;     // working window 08:00 ...
const int DAY_END    = 20 * 60;    // ... 20:00
const int NODEF      = -999999;    // "no default value" marker
const char* DATA_FILE = "events.dat";
const char* ICS_FILE  = "schedule.ics";

const char* VENUE[NUM_VENUES] = {"Main Auditorium", "Conference Hall", "Seminar Room"};
const char* PRIO[4]   = {"", "Low", "Medium", "High"};
const char* REPEAT[4] = {"none", "daily", "weekly", "monthly"};
const char* DAYFULL[7] = {"Sunday", "Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday"};
const char* MONTHN[12] = {"January", "February", "March", "April", "May", "June", "July",
                          "August", "September", "October", "November", "December"};

// ------------------------------ data types -----------------------------
struct Event {
    bool active;
    int id;                    // id = array index + 1 (direct addressing)
    string title, category;
    int date;                  // days since 1970-01-01
    int start, end;            // minutes since midnight
    int venue;                 // 0..2
    int priority;              // 1 low, 2 medium, 3 high
    int reminder;              // minutes before start, -1 = none
    int seriesId;              // 0 = not recurring
    int flexible;              // 1 = may be moved to any venue
    Event() : active(false), id(0), date(0), start(0), end(0), venue(0),
              priority(2), reminder(-1), seriesId(0), flexible(0) {}
};

struct Action {                // one entry of the UNDO stack
    int type;                  // 1 add, 2 delete, 3 edit, 4 promoted from waitlist
    int id, group;
    Event before, after;
};

struct BItem {                 // item of a batch (greedy) request
    string title, category;
    int start, end, priority;
};

// ------------------------------ globals --------------------------------
Event  events[MAX_EVENTS];
int    eventCount = 0;

Event  waitQ[MAX_WAIT];        // circular queue
int    wHead = 0, wCount = 0;

Action undoStack[MAX_UNDO];    // stack
int    undoTop = 0;

int    nextGroup = 1, nextSeries = 1, bufferMin = 0;
int    sortKey[MAX_EVENTS];
int    sortTmp[MAX_EVENTS];

// ------------------------------ string helpers -------------------------
string trim(const string& s) {
    size_t a = 0, b = s.size();
    while (a < b && (s[a] == ' ' || s[a] == '\t' || s[a] == '\r')) a++;
    while (b > a && (s[b - 1] == ' ' || s[b - 1] == '\t' || s[b - 1] == '\r')) b--;
    return s.substr(a, b - a);
}
string lower(string s) {
    for (size_t i = 0; i < s.size(); i++) if (s[i] >= 'A' && s[i] <= 'Z') s[i] += 32;
    return s;
}
bool containsIC(const string& hay, const string& needle) {
    if (needle.empty()) return true;
    return lower(hay).find(lower(needle)) != string::npos;
}
bool isDigit(char c) { return c >= '0' && c <= '9'; }
bool isInteger(const string& s) {
    size_t i = 0;
    if (s.empty()) return false;
    if (s[0] == '-') i = 1;
    if (i >= s.size() || s.size() - i > 7) return false;
    for (; i < s.size(); i++) if (!isDigit(s[i])) return false;
    return true;
}
string pad2(int v) { string s = ""; s += char('0' + (v / 10) % 10); s += char('0' + v % 10); return s; }
string repeatStr(char c, int n) { string s = ""; for (int i = 0; i < n; i++) s += c; return s; }

// ------------------------------ date / time ----------------------------
bool isLeap(int y) { return (y % 4 == 0 && y % 100 != 0) || y % 400 == 0; }
int daysInMonth(int y, int m) {
    static const int d[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    if (m == 2 && isLeap(y)) return 29;
    return d[m - 1];
}
int toSerial(int y, int m, int d) {          // civil date -> days since 1970-01-01
    y -= (m <= 2);
    int era = (y >= 0 ? y : y - 399) / 400;
    int yoe = y - era * 400;
    int doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
    int doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
    return era * 146097 + doe - 719468;
}
void fromSerial(int z, int& y, int& m, int& d) {
    z += 719468;
    int era = (z >= 0 ? z : z - 146096) / 146097;
    int doe = z - era * 146097;
    int yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
    y = yoe + era * 400;
    int doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
    int mp = (5 * doy + 2) / 153;
    d = doy - (153 * mp + 2) / 5 + 1;
    m = mp < 10 ? mp + 3 : mp - 9;
    if (m <= 2) y++;
}
int weekday(int serial) { int w = (serial + 4) % 7; if (w < 0) w += 7; return w; }   // 0 = Sunday
string dateStr(int serial) {
    int y, m, d; fromSerial(serial, y, m, d);
    return pad2(y / 100) + pad2(y % 100) + "-" + pad2(m) + "-" + pad2(d);
}
bool parseDate(const string& s, int& serial) {
    if (s.size() != 10) return false;
    for (int i = 0; i < 10; i++) {
        if (i == 4 || i == 7) { if (s[i] != '-') return false; }
        else if (!isDigit(s[i])) return false;
    }
    int y = atoi(s.substr(0, 4).c_str()), m = atoi(s.substr(5, 2).c_str()), d = atoi(s.substr(8, 2).c_str());
    if (y < 1970 || y > 2200 || m < 1 || m > 12 || d < 1 || d > daysInMonth(y, m)) return false;
    serial = toSerial(y, m, d);
    return true;
}
string fmtTime(int mins) { return pad2(mins / 60) + ":" + pad2(mins % 60); }
bool parseTime(const string& t, int& mins) {
    size_t c = t.find(':');
    if (c == string::npos || (c != 1 && c != 2) || t.size() != c + 3) return false;
    int h = 0;
    for (size_t i = 0; i < c; i++) { if (!isDigit(t[i])) return false; h = h * 10 + (t[i] - '0'); }
    if (!isDigit(t[c + 1]) || !isDigit(t[c + 2])) return false;
    int m = (t[c + 1] - '0') * 10 + (t[c + 2] - '0');
    if (h > 23 || m > 59) return false;
    mins = h * 60 + m;
    return true;
}
int todaySerial() { time_t t = time(0); tm* l = localtime(&t); return toSerial(l->tm_year + 1900, l->tm_mon + 1, l->tm_mday); }
int nowMinutes()  { time_t t = time(0); tm* l = localtime(&t); return l->tm_hour * 60 + l->tm_min; }
int occurrenceDate(int base, int rep, int k) {   // k-th repetition
    if (rep == 1) return base + k;
    if (rep == 2) return base + 7 * k;
    int y, m, d; fromSerial(base, y, m, d);
    int tot = y * 12 + (m - 1) + k;
    y = tot / 12; m = tot % 12 + 1;
    if (d > daysInMonth(y, m)) d = daysInMonth(y, m);
    return toSerial(y, m, d);
}

// ------------------------------ input helpers --------------------------
string ask(const string& prompt) {
    cout << prompt;
    string s;
    if (!getline(cin, s)) { cout << "\n"; exit(0); }
    return trim(s);
}
int askInt(const string& prompt, int lo, int hi, int def = NODEF) {
    while (true) {
        string s = ask(prompt);
        if (s.empty() && def != NODEF) return def;
        if (isInteger(s)) { int v = atoi(s.c_str()); if (v >= lo && v <= hi) return v; }
        cout << "  Please enter a number between " << lo << " and " << hi << ".\n";
    }
}
int askDate(const string& label, int def = NODEF) {
    while (true) {
        string p = label + " (YYYY-MM-DD)";
        if (def != NODEF && def >= 0) p += " [" + dateStr(def) + "]";
        string s = ask(p + ": ");
        if (s.empty() && def != NODEF) return def;
        int v;
        if (parseDate(s, v)) return v;
        cout << "  Invalid date. Use YYYY-MM-DD (e.g. 2026-11-23).\n";
    }
}
int askTime(const string& label, int def = NODEF) {
    while (true) {
        string p = label + " (HH:mm)";
        if (def != NODEF && def >= 0) p += " [" + fmtTime(def) + "]";
        string s = ask(p + ": ");
        if (s.empty() && def != NODEF) return def;
        int v;
        if (parseTime(s, v)) return v;
        cout << "  Invalid time. Use HH:mm (e.g. 09:30).\n";
    }
}
bool askYes(const string& prompt) { string a = lower(ask(prompt + " (y/n): ")); return a == "y" || a == "yes"; }

// ------------------------------ sorting (merge sort) -------------------
// Sorts the index array a[lo..hi] by key[a[i]]  - O(n log n), stable.
void msort(int a[], int lo, int hi, const int key[]) {
    if (lo >= hi) return;
    int mid = (lo + hi) / 2;
    msort(a, lo, mid, key);
    msort(a, mid + 1, hi, key);
    int i = lo, j = mid + 1, k = lo;
    while (i <= mid && j <= hi) sortTmp[k++] = (key[a[i]] <= key[a[j]]) ? a[i++] : a[j++];
    while (i <= mid) sortTmp[k++] = a[i++];
    while (j <= hi)  sortTmp[k++] = a[j++];
    for (k = lo; k <= hi; k++) a[k] = sortTmp[k];
}
void sortEventIdx(int a[], int n) {            // chronological order
    for (int i = 0; i < n; i++) {
        const Event& e = events[a[i]];
        sortKey[a[i]] = (e.date * 1440 + e.start) * 3 + e.venue;
    }
    msort(a, 0, n - 1, sortKey);
}

// ------------------------------ event store ----------------------------
bool validId(int id) { return id >= 1 && id <= eventCount && events[id - 1].active; }

string venueName(int v) { return (v >= 0 && v < NUM_VENUES) ? VENUE[v] : "?"; }

void printEvent(const Event& e, bool showDate) {
    cout << "  #" << left << setw(4) << e.id << " ";
    if (showDate) cout << dateStr(e.date) << " ";
    cout << fmtTime(e.start) << "-" << fmtTime(e.end) << "  " << e.title
         << "  @" << venueName(e.venue) << "  [" << PRIO[e.priority] << "]";
    if (!e.category.empty()) cout << " {" << e.category << "}";
    if (e.seriesId) cout << " (series " << e.seriesId << ")";
    if (e.reminder >= 0) cout << " (remind " << e.reminder << "m)";
    cout << "\n";
}

// -------------------- conflict detection / slot finding ----------------
bool clash(const Event& a, int date, int s, int e) {
    return a.date == date && s < a.end + bufferMin && a.start < e + bufferMin;
}
int findConflicts(int venue, int date, int s, int e, int ignoreId, int out[], int maxOut) {
    int c = 0;
    for (int i = 0; i < eventCount && c < maxOut; i++)
        if (events[i].active && events[i].id != ignoreId && events[i].venue == venue && clash(events[i], date, s, e))
            out[c++] = i;
    return c;
}
bool isFree(int venue, int date, int s, int e, int ignoreId) {
    for (int i = 0; i < eventCount; i++)
        if (events[i].active && events[i].id != ignoreId && events[i].venue == venue && clash(events[i], date, s, e))
            return false;
    return true;
}
// earliest start >= from where a block of 'dur' minutes fits in 'venue'
bool nextFreeSlot(int venue, int date, int dur, int from, int ignoreId, int& outStart) {
    int s = from < DAY_START ? DAY_START : from;
    while (s + dur <= DAY_END) {
        int c[64];
        int n = findConflicts(venue, date, s, s + dur, ignoreId, c, 64);
        if (n == 0) { outStart = s; return true; }
        int m = s;
        for (int i = 0; i < n; i++) if (events[c[i]].end + bufferMin > m) m = events[c[i]].end + bufferMin;
        s = m;                                  // jump past the blocking event
    }
    return false;
}
bool earliestSlotAnyVenue(int date, int dur, int from, int ignoreId, int& bestV, int& bestS) {
    bool found = false;
    for (int v = 0; v < NUM_VENUES; v++) {
        int s;
        if (nextFreeSlot(v, date, dur, from, ignoreId, s) && (!found || s < bestS)) { found = true; bestV = v; bestS = s; }
    }
    return found;
}
bool findEarliestWithinDays(int date, int dur, int from, int ignoreId, int days, int& oD, int& oV, int& oS) {
    for (int k = 0; k < days; k++)
        if (earliestSlotAnyVenue(date + k, dur, k == 0 ? from : DAY_START, ignoreId, oV, oS)) { oD = date + k; return true; }
    return false;
}
// best-fit: among free venues choose the one whose previous event ends closest to s
int bestFitVenue(int date, int s, int e, int ignoreId) {
    int best = -1, bestEnd = -2;
    for (int v = 0; v < NUM_VENUES; v++) {
        if (!isFree(v, date, s, e, ignoreId)) continue;
        int last = -1;
        for (int i = 0; i < eventCount; i++)
            if (events[i].active && events[i].venue == v && events[i].date == date && events[i].end <= s && events[i].end > last)
                last = events[i].end;
        if (last > bestEnd) { bestEnd = last; best = v; }
    }
    return best;
}
void printSlotConflicts(int date, int s, int e, int venue, int ignoreId) {
    int out[64];
    if (venue >= 0) {
        int n = findConflicts(venue, date, s, e, ignoreId, out, 64);
        cout << "  " << venueName(venue) << ", " << fmtTime(s) << "-" << fmtTime(e) << " clashes with:\n";
        for (int k = 0; k < n; k++) { cout << "   X"; printEvent(events[out[k]], false); }
    } else {
        for (int v = 0; v < NUM_VENUES; v++) {
            int n = findConflicts(v, date, s, e, ignoreId, out, 64);
            cout << "  " << venueName(v) << ": ";
            if (n == 0) { cout << "free\n"; continue; }
            cout << "busy, clashes with\n";
            for (int k = 0; k < n; k++) { cout << "   X"; printEvent(events[out[k]], false); }
        }
    }
    if (bufferMin > 0) cout << "  (a " << bufferMin << "-minute buffer is kept between events)\n";
}

// ------------------------------ UNDO stack -----------------------------
void pushUndo(int type, int id, const Event& b, const Event& a, int group) {
    if (undoTop == MAX_UNDO) {                          // drop the oldest
        for (int i = 1; i < MAX_UNDO; i++) undoStack[i - 1] = undoStack[i];
        undoTop--;
    }
    undoStack[undoTop].type = type; undoStack[undoTop].id = id; undoStack[undoTop].group = group;
    undoStack[undoTop].before = b;  undoStack[undoTop].after = a;
    undoTop++;
}

// ------------------------------ waitlist queue -------------------------
bool enqueue(const Event& e) {
    if (wCount >= MAX_WAIT) { cout << "  Waitlist is full.\n"; return false; }
    waitQ[(wHead + wCount) % MAX_WAIT] = e;
    wCount++;
    return true;
}
Event dequeue() {
    Event e = waitQ[wHead];
    wHead = (wHead + 1) % MAX_WAIT;
    wCount--;
    return e;
}

// ------------------------------ raw operations -------------------------
int addRaw(Event e, int group, int type) {
    if (eventCount >= MAX_EVENTS) { cout << "  Storage full.\n"; return -1; }
    Event before = e;
    e.id = eventCount + 1; e.active = true;
    events[eventCount++] = e;
    pushUndo(type, e.id, before, e, group);
    return e.id;
}
void deleteRaw(int id, int group) {
    Event before = events[id - 1];
    events[id - 1].active = false;
    pushUndo(2, id, before, events[id - 1], group);
}
// Try to place waitlisted events into freed slots. Higher priority first.
int promoteWaitlist(int group) {
    int promoted = 0;
    for (int p = 3; p >= 1; p--) {
        int n = wCount;
        for (int k = 0; k < n; k++) {
            Event e = dequeue();
            bool placed = false;
            if (e.priority == p) {
                int v = -1;
                if (isFree(e.venue, e.date, e.start, e.end, 0)) v = e.venue;
                else if (e.flexible) v = bestFitVenue(e.date, e.start, e.end, 0);
                if (v != -1) {
                    e.venue = v;
                    int id = addRaw(e, group, 4);
                    if (id > 0) {
                        cout << "  >> Waitlist: '" << e.title << "' is now scheduled on " << dateStr(e.date) << " "
                             << fmtTime(e.start) << "-" << fmtTime(e.end) << " @" << venueName(v) << " (#" << id << ")\n";
                        placed = true; promoted++;
                    }
                }
            }
            if (!placed) enqueue(e);
        }
    }
    return promoted;
}
void undoLast() {
    if (undoTop == 0) { cout << "Nothing to undo.\n"; return; }
    int g = undoStack[undoTop - 1].group, count = 0;
    while (undoTop > 0 && undoStack[undoTop - 1].group == g) {
        Action a = undoStack[--undoTop];
        if (a.type == 1 || a.type == 4) {
            events[a.id - 1].active = false;
            if (a.id == eventCount) eventCount--;       // LIFO => safe to reuse the slot
            if (a.type == 4) enqueue(a.before);         // back to the waitlist
        } else events[a.id - 1] = a.before;             // delete / edit
        count++;
    }
    cout << "Undone " << count << " change(s).\n";
}

// ------------------------------ ADD EVENT ------------------------------
// bump lower priority events out of a venue so the new one fits
void bumpAndPlace(Event e, int bv, int group) {
    int out[64];
    int n = findConflicts(bv, e.date, e.start, e.end, 0, out, 64);
    Event moved[64];
    for (int i = 0; i < n; i++) { moved[i] = events[out[i]]; deleteRaw(events[out[i]].id, group); }
    e.venue = bv;
    int id = addRaw(e, group, 1);
    cout << "  Scheduled '" << e.title << "' (#" << id << ") @" << venueName(bv) << ".\n";
    for (int i = 0; i < n; i++) {
        Event m = moved[i];
        int dur = m.end - m.start, d = 0, v = 0, s = 0;
        if (findEarliestWithinDays(m.date, dur, m.start, 0, 7, d, v, s)) {
            m.date = d; m.venue = v; m.start = s; m.end = s + dur;
            int nid = addRaw(m, group, 1);
            cout << "  Bumped '" << m.title << "' moved to " << dateStr(d) << " " << fmtTime(s) << "-" << fmtTime(s + dur)
                 << " @" << venueName(v) << " (#" << nid << ")\n";
        } else {
            m.flexible = 1; enqueue(m);
            cout << "  Bumped '" << m.title << "' had no free slot -> moved to the waitlist.\n";
        }
    }
}

// interactive resolution for ONE event that cannot be placed
void resolveSingle(Event e) {
    int group = nextGroup++;
    int dur = e.end - e.start;
    cout << "\n*** CONFLICT: '" << e.title << "' on " << dateStr(e.date) << " " << fmtTime(e.start) << "-" << fmtTime(e.end) << " ***\n";
    printSlotConflicts(e.date, e.start, e.end, e.flexible ? -1 : e.venue, 0);

    int s1 = -1, v2 = -1, d3 = 0, v3 = 0, s3 = 0, bv = -1;
    bool o1 = false, o2 = false, o3 = false, o4 = false;
    if (!e.flexible) {
        o1 = nextFreeSlot(e.venue, e.date, dur, e.start, 0, s1);
        v2 = bestFitVenue(e.date, e.start, e.end, 0); o2 = v2 >= 0;
    }
    o3 = findEarliestWithinDays(e.date, dur, e.start, 0, 7, d3, v3, s3);
    int bestCnt = 1000;
    for (int v = 0; v < NUM_VENUES; v++) {
        if (!e.flexible && v != e.venue) continue;
        int out[64], n = findConflicts(v, e.date, e.start, e.end, 0, out, 64);
        bool ok = n > 0;
        for (int i = 0; i < n; i++) if (events[out[i]].priority >= e.priority) ok = false;
        if (ok && n < bestCnt) { bestCnt = n; bv = v; }
    }
    o4 = bv >= 0;

    cout << "\nWhat would you like to do?\n";
    if (o1) cout << "  1) Same venue, later: " << fmtTime(s1) << "-" << fmtTime(s1 + dur) << " @" << venueName(e.venue) << "\n";
    if (o2) cout << "  2) Same time, other venue: @" << venueName(v2) << "\n";
    if (o3) cout << "  3) Earliest free slot: " << dateStr(d3) << " " << fmtTime(s3) << "-" << fmtTime(s3 + dur) << " @" << venueName(v3) << "\n";
    if (o4) cout << "  4) Priority bump: move " << bestCnt << " lower-priority event(s) out of " << venueName(bv) << "\n";
    cout << "  5) Add to waitlist (auto-scheduled when a slot frees up)\n  0) Cancel\n";
    while (true) {
        int c = askInt("Choice: ", 0, 5);
        if (c == 0) { cout << "Cancelled.\n"; return; }
        if (c == 1 && o1) { e.start = s1; e.end = s1 + dur; }
        else if (c == 2 && o2) { e.venue = v2; }
        else if (c == 3 && o3) { e.date = d3; e.venue = v3; e.start = s3; e.end = s3 + dur; }
        else if (c == 4 && o4) { bumpAndPlace(e, bv, group); return; }
        else if (c == 5) { e.flexible = e.flexible; if (enqueue(e)) cout << "Added to waitlist (position " << wCount << ").\n"; return; }
        else { cout << "  That option is not available.\n"; continue; }
        int id = addRaw(e, group, 1);
        if (id > 0) { cout << "Scheduled '" << e.title << "' (#" << id << ") on " << dateStr(e.date) << " "
                           << fmtTime(e.start) << "-" << fmtTime(e.end) << " @" << venueName(e.venue) << ".\n"; }
        return;
    }
}

void addEventMenu() {
    Event e;
    e.title = ask("Title: ");
    if (e.title.empty()) { cout << "Title is required.\n"; return; }
    for (size_t i = 0; i < e.title.size(); i++) if (e.title[i] == '|') e.title[i] = '/';
    cout << "Categories e.g. Academic, Society, Sports, Meeting, Workshop, Social\n";
    e.category = ask("Category [General]: ");
    if (e.category.empty()) e.category = "General";
    for (size_t i = 0; i < e.category.size(); i++) if (e.category[i] == '|') e.category[i] = '/';
    e.date = askDate("Date", todaySerial());
    while (true) {
        e.start = askTime("Start");
        e.end = askTime("End");
        if (e.start < e.end) break;
        cout << "  Start time must be before end time.\n";
    }
    cout << "Venues: 1) " << VENUE[0] << "  2) " << VENUE[1] << "  3) " << VENUE[2] << "\n";
    int v = askInt("Venue 1-3 (0 = auto best fit) [0]: ", 0, 3, 0);
    e.flexible = (v == 0); e.venue = v == 0 ? -1 : v - 1;
    e.priority = askInt("Priority 1=Low 2=Medium 3=High [2]: ", 1, 3, 2);
    e.reminder = askInt("Reminder minutes before start (-1 = none) [-1]: ", -1, 10080, -1);
    int rep = askInt("Repeat 0=no 1=daily 2=weekly 3=monthly [0]: ", 0, 3, 0);
    int count = 1;
    if (rep) { count = askInt("Total occurrences (2-52) [4]: ", 2, 52, 4); e.seriesId = nextSeries; }

    int oDate[52], oVen[52], conflicts = 0;
    for (int k = 0; k < count; k++) {
        oDate[k] = occurrenceDate(e.date, rep, k);
        if (e.flexible) oVen[k] = bestFitVenue(oDate[k], e.start, e.end, 0);
        else oVen[k] = isFree(e.venue, oDate[k], e.start, e.end, 0) ? e.venue : -1;
        if (oVen[k] < 0) conflicts++;
    }

    if (count == 1) {
        if (conflicts == 0) {
            e.venue = oVen[0];
            int id = addRaw(e, nextGroup++, 1);
            if (id > 0) cout << "Scheduled '" << e.title << "' (#" << id << ") on " << dateStr(e.date) << " "
                             << fmtTime(e.start) << "-" << fmtTime(e.end) << " @" << venueName(e.venue) << ".\n";
        } else resolveSingle(e);
        return;
    }

    // recurring
    cout << "\nRecurrence (" << REPEAT[rep] << ", " << count << " occurrences):\n";
    for (int k = 0; k < count; k++) {
        cout << "  " << dateStr(oDate[k]) << " " << left << setw(9) << DAYFULL[weekday(oDate[k])];
        if (oVen[k] >= 0) cout << " OK        @" << venueName(oVen[k]) << "\n";
        else {
            cout << " CONFLICT\n";
            printSlotConflicts(oDate[k], e.start, e.end, e.flexible ? -1 : e.venue, 0);
        }
    }
    if (conflicts > 0) {
        cout << "\n" << conflicts << " occurrence(s) conflict.\n  1) Add only the free occurrences\n"
             << "  2) Add free ones and put the conflicting ones on the waitlist\n  0) Cancel\n";
        int c = askInt("Choice: ", 0, 2);
        if (c == 0) { cout << "Cancelled.\n"; return; }
        int group = nextGroup++, added = 0, waited = 0;
        for (int k = 0; k < count; k++) {
            Event o = e; o.date = oDate[k];
            if (oVen[k] >= 0) { o.venue = oVen[k]; if (addRaw(o, group, 1) > 0) added++; }
            else if (c == 2) { if (enqueue(o)) waited++; }
        }
        nextSeries++;
        cout << "Added " << added << " occurrence(s)" << (c == 2 ? ", waitlisted " : "") ;
        if (c == 2) cout << waited;
        cout << ".\n";
        return;
    }
    int group = nextGroup++, added = 0;
    for (int k = 0; k < count; k++) { Event o = e; o.date = oDate[k]; o.venue = oVen[k]; if (addRaw(o, group, 1) > 0) added++; }
    nextSeries++;
    cout << "Scheduled " << added << " occurrences without conflicts.\n";
}

// ------------------------------ EDIT / DELETE --------------------------
void editEvent() {
    int id = askInt("Event ID to edit (0 = cancel): ", 0, MAX_EVENTS, 0);
    if (!id) return;
    if (!validId(id)) { cout << "No such event.\n"; return; }
    Event old = events[id - 1], ne = old;
    cout << "Editing:\n"; printEvent(old, true);
    cout << "(press Enter to keep the current value)\n";
    string s = ask("Title [" + old.title + "]: ");
    if (!s.empty()) { for (size_t i = 0; i < s.size(); i++) if (s[i] == '|') s[i] = '/'; ne.title = s; }
    s = ask("Category [" + old.category + "]: ");
    if (!s.empty()) { for (size_t i = 0; i < s.size(); i++) if (s[i] == '|') s[i] = '/'; ne.category = s; }
    ne.date = askDate("Date", old.date);
    ne.start = askTime("Start", old.start);
    ne.end = askTime("End", old.end);
    if (ne.start >= ne.end) { cout << "Start must be before end. Edit cancelled.\n"; return; }
    ne.venue = askInt("Venue 1-3 [" + string(1, char('1' + old.venue)) + "]: ", 1, 3, old.venue + 1) - 1;
    ne.priority = askInt("Priority 1-3 [" + string(1, char('0' + old.priority)) + "]: ", 1, 3, old.priority);
    ne.reminder = askInt("Reminder minutes (-1 none) [" + to_string(old.reminder) + "]: ", -1, 10080, old.reminder);

    int dur = ne.end - ne.start;
    if (!isFree(ne.venue, ne.date, ne.start, ne.end, id)) {
        cout << "\n*** CONFLICT ***\n";
        printSlotConflicts(ne.date, ne.start, ne.end, ne.venue, id);
        int ss;
        if (nextFreeSlot(ne.venue, ne.date, dur, ne.start, id, ss) &&
            askYes("Move it to the next free slot " + fmtTime(ss) + "-" + fmtTime(ss + dur) + " instead?")) {
            ne.start = ss; ne.end = ss + dur;
        } else { cout << "Edit cancelled, event unchanged.\n"; return; }
    }
    int group = nextGroup++;
    events[id - 1] = ne;
    pushUndo(3, id, old, ne, group);
    cout << "Event updated.\n"; printEvent(ne, true);
    // time may have been freed -> waitlist
    promoteWaitlist(group);
}

void deleteEvent() {
    int id = askInt("Event ID to delete (0 = cancel): ", 0, MAX_EVENTS, 0);
    if (!id) return;
    if (!validId(id)) { cout << "No such event.\n"; return; }
    printEvent(events[id - 1], true);
    int group = nextGroup++, removed = 0;
    int series = events[id - 1].seriesId, mode = 1;
    if (series) mode = askInt("1) this event only  2) the whole series [1]: ", 1, 2, 1);
    if (!askYes("Confirm delete")) { cout << "Cancelled.\n"; return; }
    if (mode == 1) { deleteRaw(id, group); removed = 1; }
    else for (int i = 0; i < eventCount; i++)
        if (events[i].active && events[i].seriesId == series) { deleteRaw(events[i].id, group); removed++; }
    cout << "Deleted " << removed << " event(s).\n";
    promoteWaitlist(group);
}

// ------------------------------ VIEWS ----------------------------------
int collectRange(int from, int to, int venue, int out[]) {
    int n = 0;
    for (int i = 0; i < eventCount; i++)
        if (events[i].active && events[i].date >= from && events[i].date <= to && (venue < 0 || events[i].venue == venue))
            out[n++] = i;
    sortEventIdx(out, n);
    return n;
}
int bookedMinutes(int venue, int date) {
    int total = 0;
    for (int i = 0; i < eventCount; i++)
        if (events[i].active && events[i].venue == venue && events[i].date == date) {
            int a = events[i].start > DAY_START ? events[i].start : DAY_START;
            int b = events[i].end < DAY_END ? events[i].end : DAY_END;
            if (b > a) total += b - a;
        }
    return total;
}
void printBar(int venue, int date) {
    cout << "    " << fmtTime(DAY_START) << " |";
    for (int t = DAY_START; t < DAY_END; t += 30) {
        bool busy = false;
        for (int i = 0; i < eventCount; i++)
            if (events[i].active && events[i].venue == venue && events[i].date == date &&
                events[i].start < t + 30 && events[i].end > t) busy = true;
        cout << (busy ? '#' : '.');
    }
    cout << "| " << fmtTime(DAY_END) << "\n";
}
void viewDay(int date) {
    cout << "\n===== " << DAYFULL[weekday(date)] << ", " << dateStr(date) << " =====\n";
    for (int v = 0; v < NUM_VENUES; v++) {
        int pct = bookedMinutes(v, date) * 100 / (DAY_END - DAY_START);
        cout << "\n" << venueName(v) << "   (utilisation " << pct << "%)\n";
        printBar(v, date);
        int idx[MAX_EVENTS];
        int n = collectRange(date, date, v, idx);
        if (n == 0) cout << "    (no events)\n";
        for (int k = 0; k < n; k++) printEvent(events[idx[k]], false);
    }
}
void viewWeek(int date) {
    int monday = date - (weekday(date) + 6) % 7;
    cout << "\n===== Week of " << dateStr(monday) << " =====\n";
    for (int d = 0; d < 7; d++) {
        int day = monday + d;
        cout << "\n" << left << setw(9) << DAYFULL[weekday(day)] << dateStr(day) << (day == todaySerial() ? "   <-- today" : "") << "\n";
        int idx[MAX_EVENTS];
        int n = collectRange(day, day, -1, idx);
        if (n == 0) cout << "    -\n";
        for (int k = 0; k < n; k++) printEvent(events[idx[k]], false);
    }
}
void viewMonth() {
    int y, m, d; fromSerial(todaySerial(), y, m, d);
    y = askInt("Year [" + to_string(y) + "]: ", 1970, 2200, y);
    m = askInt("Month 1-12 [" + to_string(m) + "]: ", 1, 12, m);
    int first = toSerial(y, m, 1), dim = daysInMonth(y, m), wd = weekday(first);
    int c[32]; for (int i = 0; i < 32; i++) c[i] = 0;
    int total = 0, busiest = 1;
    for (int i = 0; i < eventCount; i++)
        if (events[i].active && events[i].date >= first && events[i].date < first + dim) { c[events[i].date - first + 1]++; total++; }
    for (int i = 1; i <= dim; i++) if (c[i] > c[busiest]) busiest = i;
    cout << "\n            " << MONTHN[m - 1] << " " << y << "\n";
    cout << "Su    Mo    Tu    We    Th    Fr    Sa\n";
    for (int i = 0; i < wd; i++) cout << "      ";
    for (int day = 1; day <= dim; day++) {
        cout << right << setw(2) << day;
        if (c[day]) cout << "(" << (c[day] > 9 ? '+' : char('0' + c[day])) << ")"; else cout << "   ";
        cout << " ";
        if ((wd + day) % 7 == 0) cout << "\n";
    }
    cout << "\n\nLegend: 12(3) = 3 events on the 12th.   Events this month: " << total;
    if (total) cout << "   Busiest day: " << dateStr(first + busiest - 1) << " (" << c[busiest] << ")";
    cout << "\n";
}
void viewAgenda() {
    int from = askDate("From date", todaySerial());
    int days = askInt("Number of days (1-366) [30]: ", 1, 366, 30);
    int idx[MAX_EVENTS];
    int n = collectRange(from, from + days - 1, -1, idx);
    cout << "\n===== Agenda " << dateStr(from) << " -> " << dateStr(from + days - 1) << " (" << n << " events) =====\n";
    int last = -1;
    for (int k = 0; k < n; k++) {
        const Event& e = events[idx[k]];
        if (e.date != last) { cout << "\n" << DAYFULL[weekday(e.date)] << " " << dateStr(e.date) << "\n"; last = e.date; }
        printEvent(e, false);
    }
    if (n == 0) cout << "  Nothing scheduled.\n";
}
void viewsMenu() {
    cout << "\n1) Day view   2) Week view   3) Month calendar   4) Agenda list\n";
    int c = askInt("Choice: ", 1, 4);
    if (c == 1) viewDay(askDate("Date", todaySerial()));
    else if (c == 2) viewWeek(askDate("Any date in the week", todaySerial()));
    else if (c == 3) viewMonth();
    else viewAgenda();
}

// ------------------------------ SEARCH ---------------------------------
void searchMenu() {
    string kw = ask("Keyword in title (blank = any): ");
    string cat = ask("Category (blank = any): ");
    int v = askInt("Venue 0=any 1-3 [0]: ", 0, NUM_VENUES, 0) - 1;
    int minP = askInt("Minimum priority 1-3 [1]: ", 1, 3, 1);
    int from = askDate("From date (blank = any)", -1);
    int to = askDate("To date   (blank = any)", -1);
    int idx[MAX_EVENTS], n = 0;
    for (int i = 0; i < eventCount; i++) {
        const Event& e = events[i];
        if (!e.active || !containsIC(e.title, kw) || !containsIC(e.category, cat)) continue;
        if (v >= 0 && e.venue != v) continue;
        if (e.priority < minP) continue;
        if (from >= 0 && e.date < from) continue;
        if (to >= 0 && e.date > to) continue;
        idx[n++] = i;
    }
    sortEventIdx(idx, n);
    cout << "\n" << n << " match(es):\n";
    for (int k = 0; k < n; k++) printEvent(events[idx[k]], true);
}

// ------------------------------ FREE SLOTS -----------------------------
void freeSlotsMenu() {
    int date = askDate("Date", todaySerial());
    cout << "\nFree intervals on " << dateStr(date) << " (" << fmtTime(DAY_START) << "-" << fmtTime(DAY_END) << "):\n";
    for (int v = 0; v < NUM_VENUES; v++) {
        int idx[MAX_EVENTS], n = collectRange(date, date, v, idx);
        cout << "  " << venueName(v) << ":";
        int cur = DAY_START, shown = 0;
        for (int k = 0; k < n; k++) {                       // sweep line over sorted events
            int gapEnd = events[idx[k]].start - bufferMin;
            if (gapEnd > cur) { cout << " [" << fmtTime(cur) << "-" << fmtTime(gapEnd) << "]"; shown++; }
            if (events[idx[k]].end + bufferMin > cur) cur = events[idx[k]].end + bufferMin;
        }
        if (cur < DAY_END) { cout << " [" << fmtTime(cur) << "-" << fmtTime(DAY_END) << "]"; shown++; }
        if (!shown) cout << " fully booked";
        cout << "\n";
    }
    int dur = askInt("\nFind the earliest slot for a duration in minutes (0 = skip) [0]: ", 0, 720, 0);
    if (!dur) return;
    int from = askTime("Not before", DAY_START);
    cout << "Earliest option per venue (next 14 days):\n";
    for (int v = 0; v < NUM_VENUES; v++) {
        bool ok = false;
        for (int k = 0; k < 14 && !ok; k++) {
            int s;
            if (nextFreeSlot(v, date + k, dur, k == 0 ? from : DAY_START, 0, s)) {
                cout << "  " << venueName(v) << ": " << dateStr(date + k) << " " << fmtTime(s) << "-" << fmtTime(s + dur) << "\n";
                ok = true;
            }
        }
        if (!ok) cout << "  " << venueName(v) << ": nothing in 14 days\n";
    }
    int d = 0, v = 0, s = 0;
    if (findEarliestWithinDays(date, dur, from, 0, 14, d, v, s))
        cout << "BEST: " << dateStr(d) << " " << fmtTime(s) << "-" << fmtTime(s + dur) << " @" << venueName(v) << "\n";
}

// ------------------------------ BATCH (GREEDY) -------------------------
struct DemoRow { const char* t; int s, e, p; };
const DemoRow DEMO[10] = {
    {"Morning Assembly", 8 * 60, 9 * 60, 1},        {"Physics Lecture", 8 * 60 + 30, 10 * 60 + 30, 2},
    {"Happy Teachers Day", 8 * 60, 12 * 60, 2},     {"Chemistry Lab", 9 * 60, 11 * 60, 2},
    {"Career Fair", 10 * 60, 14 * 60, 3},           {"ACM Intro Session", 13 * 60, 15 * 60, 2},
    {"Procom Introductory Session", 13 * 60, 16 * 60, 2}, {"Debate Practice", 11 * 60, 12 * 60 + 30, 1},
    {"Alumni Meetup", 14 * 60, 16 * 60, 3},         {"Guest Talk", 12 * 60, 13 * 60, 2}};

void batchMenu() {
    BItem items[100]; int n = 0;
    int date = askDate("Date for the batch", todaySerial());
    cout << "1) Enter events manually   2) Load 10-event demo set\n";
    int mode = askInt("Choice [1]: ", 1, 2, 1);
    if (mode == 2) {
        for (int i = 0; i < 10; i++) { items[i].title = DEMO[i].t; items[i].category = "Demo"; items[i].start = DEMO[i].s; items[i].end = DEMO[i].e; items[i].priority = DEMO[i].p; }
        n = 10;
    } else {
        int cnt = askInt("How many events (1-100): ", 1, 100);
        for (int i = 0; i < cnt; i++) {
            cout << "\nEvent " << (i + 1) << ":\n";
            string t = ask("  Title: ");
            if (t.empty()) { cout << "  skipped\n"; continue; }
            for (size_t j = 0; j < t.size(); j++) if (t[j] == '|') t[j] = '/';
            BItem it; it.title = t; it.category = "General";
            while (true) { it.start = askTime("  Start"); it.end = askTime("  End"); if (it.start < it.end) break; cout << "  Start must be before end.\n"; }
            it.priority = askInt("  Priority 1-3 [2]: ", 1, 3, 2);
            items[n++] = it;
        }
    }
    if (n == 0) return;

    // ---- GREEDY ACTIVITY SELECTION: earliest END time first ----
    int order[100], key[100];
    for (int i = 0; i < n; i++) { order[i] = i; key[i] = items[i].end * 10 + (3 - items[i].priority); }
    msort(order, 0, n - 1, key);

    int group = nextGroup++, scheduled = 0, un[100], unCount = 0;
    cout << "\n--- Greedy scheduling (sorted by end time, best-fit venue) ---\n";
    for (int k = 0; k < n; k++) {
        const BItem& it = items[order[k]];
        int v = bestFitVenue(date, it.start, it.end, 0);
        if (v < 0) { un[unCount++] = order[k]; continue; }
        Event e; e.title = it.title; e.category = it.category; e.date = date; e.start = it.start; e.end = it.end;
        e.venue = v; e.priority = it.priority; e.flexible = 1;
        int id = addRaw(e, group, 1);
        if (id > 0) {
            scheduled++;
            cout << "  [OK] #" << left << setw(4) << id << fmtTime(e.start) << "-" << fmtTime(e.end) << "  " << e.title << "  -> " << venueName(v) << "\n";
        }
    }
    cout << "\nScheduled " << scheduled << " of " << n << " events.\n";
    if (unCount == 0) return;

    cout << "\nUnscheduled events and the reason for each conflict:\n";
    for (int u = 0; u < unCount; u++) {
        const BItem& it = items[un[u]];
        cout << "\n [X] " << it.title << "  " << fmtTime(it.start) << "-" << fmtTime(it.end) << "  [" << PRIO[it.priority] << "]\n";
        printSlotConflicts(date, it.start, it.end, -1, 0);
        int d = 0, v = 0, s = 0;
        if (findEarliestWithinDays(date, it.end - it.start, it.start, 0, 7, d, v, s))
            cout << "  Suggestion: " << dateStr(d) << " " << fmtTime(s) << "-" << fmtTime(s + it.end - it.start) << " @" << venueName(v) << "\n";
        else cout << "  Suggestion: no free slot within 7 days.\n";
    }
    cout << "\n1) Place them at the suggested slots   2) Add them to the waitlist   3) Leave them\n";
    int c = askInt("Choice [3]: ", 1, 3, 3);
    for (int u = 0; u < unCount && c != 3; u++) {
        const BItem& it = items[un[u]];
        Event e; e.title = it.title; e.category = it.category; e.date = date; e.start = it.start; e.end = it.end;
        e.priority = it.priority; e.flexible = 1; e.venue = 0;
        if (c == 2) { if (enqueue(e)) cout << "  Waitlisted: " << e.title << "\n"; continue; }
        int d = 0, v = 0, s = 0, dur = it.end - it.start;
        if (findEarliestWithinDays(date, dur, it.start, 0, 7, d, v, s)) {
            e.date = d; e.venue = v; e.start = s; e.end = s + dur;
            int id = addRaw(e, group, 1);
            cout << "  Placed '" << e.title << "' (#" << id << ") on " << dateStr(d) << " " << fmtTime(s) << "-" << fmtTime(s + dur) << " @" << venueName(v) << "\n";
        } else { enqueue(e); cout << "  No slot for '" << e.title << "' -> waitlisted\n"; }
    }
}

// ------------------------------ WAITLIST -------------------------------
void waitlistMenu() {
    cout << "\nWaitlist (" << wCount << " entries):\n";
    for (int k = 0; k < wCount; k++) {
        const Event& e = waitQ[(wHead + k) % MAX_WAIT];
        cout << "  " << (k + 1) << ") " << dateStr(e.date) << " " << fmtTime(e.start) << "-" << fmtTime(e.end) << "  " << e.title
             << "  [" << PRIO[e.priority] << "]  " << (e.flexible ? "any venue" : venueName(e.venue)) << "\n";
    }
    if (wCount == 0) { cout << "  (empty)\n"; return; }
    cout << "\n1) Try to schedule them now   2) Remove an entry   0) Back\n";
    int c = askInt("Choice [0]: ", 0, 2, 0);
    if (c == 1) { int p = promoteWaitlist(nextGroup++); cout << p << " event(s) moved from the waitlist.\n"; }
    else if (c == 2) {
        int pos = askInt("Position to remove: ", 1, wCount);
        int n = wCount;
        for (int k = 0; k < n; k++) { Event e = dequeue(); if (k != pos - 1) enqueue(e); }
        cout << "Removed.\n";
    }
}

// ------------------------------ ANALYTICS ------------------------------
string bar(int pct) { int n = pct / 5; if (n > 20) n = 20; return "[" + repeatStr('#', n) + repeatStr('.', 20 - n) + "]"; }
void analytics() {
    int from = askDate("From date", todaySerial());
    int days = askInt("Days to analyse (1-366) [7]: ", 1, 366, 7);
    int to = from + days - 1;
    long booked[NUM_VENUES] = {0, 0, 0};
    int cnt[NUM_VENUES] = {0, 0, 0}, prio[4] = {0, 0, 0, 0}, dayCnt[366], total = 0, nc = 0, longest = -1;
    string cat[30]; int catCnt[30];
    for (int i = 0; i < 366; i++) dayCnt[i] = 0;
    for (int i = 0; i < eventCount; i++) {
        const Event& e = events[i];
        if (!e.active || e.date < from || e.date > to) continue;
        int a = e.start > DAY_START ? e.start : DAY_START, b = e.end < DAY_END ? e.end : DAY_END;
        if (b > a) booked[e.venue] += b - a;
        cnt[e.venue]++; prio[e.priority]++; dayCnt[e.date - from]++; total++;
        if (longest < 0 || e.end - e.start > events[longest].end - events[longest].start) longest = i;
        int c = 0; while (c < nc && lower(cat[c]) != lower(e.category)) c++;
        if (c == nc && nc < 30) { cat[nc] = e.category; catCnt[nc] = 0; nc++; }
        if (c < nc) catCnt[c]++;
    }
    cout << "\n===== Analytics " << dateStr(from) << " -> " << dateStr(to) << " =====\n";
    cout << "Total events: " << total << "     Waitlisted: " << wCount << "\n";
    if (total == 0) return;

    int order[NUM_VENUES], pct[NUM_VENUES];
    for (int v = 0; v < NUM_VENUES; v++) { order[v] = v; pct[v] = (int)(booked[v] * 100 / ((long)days * (DAY_END - DAY_START))); }
    for (int i = 0; i < NUM_VENUES - 1; i++)                  // bubble sort, busiest first
        for (int j = 0; j < NUM_VENUES - 1 - i; j++)
            if (pct[order[j]] < pct[order[j + 1]]) { int t = order[j]; order[j] = order[j + 1]; order[j + 1] = t; }
    cout << "\nVenue utilisation (of " << fmtTime(DAY_START) << "-" << fmtTime(DAY_END) << " each day):\n";
    for (int k = 0; k < NUM_VENUES; k++) {
        int v = order[k];
        cout << "  " << left << setw(16) << venueName(v) << bar(pct[v]) << " " << setw(3) << pct[v] << "%  " << cnt[v] << " events, "
             << booked[v] / 60 << "h " << booked[v] % 60 << "m booked\n";
    }
    cout << "\nBy priority:  High " << prio[3] << "   Medium " << prio[2] << "   Low " << prio[1] << "\n";
    cout << "By category:  ";
    for (int c = 0; c < nc; c++) cout << cat[c] << " " << catCnt[c] << (c + 1 < nc ? ",  " : "");
    int bd = 0, qd = 0;
    for (int d = 1; d < days; d++) { if (dayCnt[d] > dayCnt[bd]) bd = d; if (dayCnt[d] < dayCnt[qd]) qd = d; }
    cout << "\nBusiest day:  " << dateStr(from + bd) << " (" << dayCnt[bd] << " events)\n";
    cout << "Quietest day: " << dateStr(from + qd) << " (" << dayCnt[qd] << " events)\n";
    cout << "Longest event: " << events[longest].title << " (" << (events[longest].end - events[longest].start) << " min)\n";
    cout << "Average per day: " << fixed << setprecision(1) << (double)total / days << "\n";
    cout.unsetf(ios::fixed);
}

// ------------------------------ REMINDERS ------------------------------
void remindersMenu() {
    int d = askDate("Current date", todaySerial());
    int t = askTime("Current time", nowMinutes());
    int win = askInt("Look ahead hours (1-168) [24]: ", 1, 168, 24);
    int now = d * 1440 + t, until = now + win * 60;
    int idx[MAX_EVENTS], n = 0;
    for (int i = 0; i < eventCount; i++) {
        if (!events[i].active) continue;
        int st = events[i].date * 1440 + events[i].start, en = events[i].date * 1440 + events[i].end;
        if ((st >= now && st <= until) || (st <= now && en > now)) idx[n++] = i;
    }
    sortEventIdx(idx, n);
    cout << "\nEvents from now until +" << win << "h (" << n << "):\n";
    for (int k = 0; k < n; k++) {
        const Event& e = events[idx[k]];
        int st = e.date * 1440 + e.start, diff = st - now;
        printEvent(e, true);
        if (diff <= 0) cout << "       >> HAPPENING NOW\n";
        else {
            cout << "       starts in " << diff / 60 << "h " << diff % 60 << "m";
            if (e.reminder >= 0 && diff <= e.reminder) cout << "   ** REMINDER DUE **";
            cout << "\n";
        }
    }
}

// ------------------------------ FILES ----------------------------------
int splitBar(const string& s, string parts[], int maxP) {
    int n = 0; string cur;
    for (size_t i = 0; i <= s.size(); i++) {
        if (i == s.size() || s[i] == '|') { if (n < maxP) parts[n++] = cur; cur = ""; }
        else cur += s[i];
    }
    return n;
}
void writeEvent(ofstream& f, const Event& e) {
    f << e.id << '|' << (e.active ? 1 : 0) << '|' << e.title << '|' << e.category << '|' << e.date << '|' << e.start << '|'
      << e.end << '|' << e.venue << '|' << e.priority << '|' << e.reminder << '|' << e.seriesId << '|' << e.flexible << '\n';
}
bool readEvent(const string& line, Event& e) {
    string p[12];
    if (splitBar(line, p, 12) != 12) return false;
    e.id = atoi(p[0].c_str()); e.active = p[1] == "1"; e.title = p[2]; e.category = p[3];
    e.date = atoi(p[4].c_str()); e.start = atoi(p[5].c_str()); e.end = atoi(p[6].c_str());
    e.venue = atoi(p[7].c_str()); e.priority = atoi(p[8].c_str()); e.reminder = atoi(p[9].c_str());
    e.seriesId = atoi(p[10].c_str()); e.flexible = atoi(p[11].c_str());
    if (e.venue < -1 || e.venue >= NUM_VENUES || e.priority < 1 || e.priority > 3) return false;
    if (e.venue < 0) e.venue = 0;
    return true;
}
void saveData() {
    ofstream f(DATA_FILE);
    if (!f) return;
    f << "SCHED1\n" << bufferMin << '|' << nextSeries << '\n' << eventCount << '\n';
    for (int i = 0; i < eventCount; i++) writeEvent(f, events[i]);
    f << wCount << '\n';
    for (int k = 0; k < wCount; k++) writeEvent(f, waitQ[(wHead + k) % MAX_WAIT]);
}
bool loadData() {
    ifstream f(DATA_FILE);
    if (!f) return false;
    string line;
    if (!getline(f, line) || trim(line) != "SCHED1") return false;
    getline(f, line);
    string p[2];
    if (splitBar(line, p, 2) == 2) { bufferMin = atoi(p[0].c_str()); nextSeries = atoi(p[1].c_str()); }
    getline(f, line);
    int n = atoi(line.c_str());
    if (n < 0 || n > MAX_EVENTS) return false;
    eventCount = 0;
    for (int i = 0; i < n; i++) {
        if (!getline(f, line)) return false;
        Event e;
        if (!readEvent(line, e)) return false;
        events[eventCount++] = e;
    }
    wHead = wCount = 0;
    getline(f, line);
    int w = atoi(line.c_str());
    for (int k = 0; k < w && k < MAX_WAIT; k++) {
        if (!getline(f, line)) break;
        Event e;
        if (readEvent(line, e)) { e.active = false; enqueue(e); }
    }
    undoTop = 0;
    return true;
}
string icsClean(const string& s) {
    string r = s;
    for (size_t i = 0; i < r.size(); i++) if (r[i] == ',' || r[i] == ';' || r[i] == '\\') r[i] = ' ';
    return r;
}
string icsStamp(int date, int mins) {
    int y, m, d; fromSerial(date, y, m, d);
    return pad2(y / 100) + pad2(y % 100) + pad2(m) + pad2(d) + "T" + pad2(mins / 60) + pad2(mins % 60) + "00";
}
void exportICS() {
    ofstream f(ICS_FILE, ios::binary);
    if (!f) { cout << "Could not write " << ICS_FILE << "\n"; return; }
    int now = todaySerial(), cnt = 0;
    f << "BEGIN:VCALENDAR\r\nVERSION:2.0\r\nPRODID:-//EventScheduler//EN\r\nCALSCALE:GREGORIAN\r\n";
    for (int i = 0; i < eventCount; i++) {
        const Event& e = events[i];
        if (!e.active) continue;
        int pr = e.priority == 3 ? 1 : (e.priority == 2 ? 5 : 9);
        f << "BEGIN:VEVENT\r\nUID:event" << e.id << "@eventscheduler\r\nDTSTAMP:" << icsStamp(now, 0) << "Z\r\n"
          << "DTSTART:" << icsStamp(e.date, e.start) << "\r\nDTEND:" << icsStamp(e.date, e.end) << "\r\n"
          << "SUMMARY:" << icsClean(e.title) << "\r\nLOCATION:" << venueName(e.venue) << "\r\n"
          << "CATEGORIES:" << icsClean(e.category) << "\r\nPRIORITY:" << pr << "\r\n";
        if (e.reminder >= 0)
            f << "BEGIN:VALARM\r\nACTION:DISPLAY\r\nDESCRIPTION:" << icsClean(e.title) << "\r\nTRIGGER:-PT" << e.reminder << "M\r\nEND:VALARM\r\n";
        f << "END:VEVENT\r\n";
        cnt++;
    }
    f << "END:VCALENDAR\r\n";
    cout << "Exported " << cnt << " event(s) to " << ICS_FILE << " (import it in Google/Outlook/Apple Calendar).\n";
}
void settingsMenu() {
    cout << "\n1) Export .ics calendar file   2) Save now   3) Reload from file\n"
         << "4) Set buffer time between events (now " << bufferMin << " min)   5) Clear ALL data\n";
    int c = askInt("Choice: ", 1, 5);
    if (c == 1) exportICS();
    else if (c == 2) { saveData(); cout << "Saved to " << DATA_FILE << ".\n"; }
    else if (c == 3) cout << (loadData() ? "Loaded.\n" : "No valid save file found.\n");
    else if (c == 4) {
        bufferMin = askInt("Buffer minutes (0-120) [0]: ", 0, 120, 0);
        cout << "Buffer set to " << bufferMin << " minutes (applies to new bookings).\n";
    } else if (askYes("This deletes every event. Sure?")) {
        eventCount = 0; wHead = wCount = 0; undoTop = 0;
        cout << "All data cleared.\n";
    }
}

// ------------------------------ MAIN -----------------------------------
int main() {
    cout << "=====================================================\n"
         << "          EVENT SCHEDULING SYSTEM  (C++ / DSA)\n"
         << "=====================================================\n";
    if (loadData()) cout << "Loaded " << eventCount << " saved event slot(s) from " << DATA_FILE << ".\n";
    int choice;
    do {
        cout << "\n--------------------- MAIN MENU ---------------------\n"
             << " 1) Add event (single / recurring)    7) Free-slot finder\n"
             << " 2) Edit event                        8) Batch scheduler (greedy)\n"
             << " 3) Delete event                      9) Waitlist\n"
             << " 4) Undo last action                 10) Analytics dashboard\n"
             << " 5) Calendar views                   11) Reminders / upcoming\n"
             << " 6) Search & filter                  12) Export / save / settings\n"
             << " 0) Exit\n";
        choice = askInt("Choice: ", 0, 12);
        switch (choice) {
            case 1: addEventMenu(); break;
            case 2: editEvent(); break;
            case 3: deleteEvent(); break;
            case 4: undoLast(); break;
            case 5: viewsMenu(); break;
            case 6: searchMenu(); break;
            case 7: freeSlotsMenu(); break;
            case 8: batchMenu(); break;
            case 9: waitlistMenu(); break;
            case 10: analytics(); break;
            case 11: remindersMenu(); break;
            case 12: settingsMenu(); break;
        }
        saveData();                                   // auto-save after every action
    } while (choice != 0);
    cout << "Schedule saved. Goodbye!\n";
    return 0;
}

/* ---------------------------- COMPLEXITY ----------------------------
   n = events stored, V = 3 venues
   conflict check / isFree ..... O(n)
   next free slot .............. O(n * k) k = events jumped over
   merge sort (views/search) ... O(n log n)
   greedy batch ................ O(m log m + m * V * n)
   undo / queue push-pop ....... O(1)
   waitlist promotion .......... O(3 * w * V * n)
   event lookup by id .......... O(1)  (direct addressing)
   Space: O(MAX_EVENTS) fixed arrays, no dynamic containers
----------------------------------------------------------------------*/
