/* Intentional native waits must not be mistaken for a stalled game loop.
 *
 * Two kinds. A modal wait (a message box, a file dialog) lasts as long as the
 * player likes. A slow step (FORK-094) is work of the game's own that one call
 * can spend seconds in on some machines: a shader in the driver, an
 * antivirus reading a new program. It says what it is and how long it may
 * take at most, and the stall watchdog (main.c) waits that long and no longer.
 * A step that begins or ends also counts as progress, so many short steps in
 * one frame are no freeze. Only Windows has the watchdog. */
#ifndef PORT_MODAL_H
#define PORT_MODAL_H
#ifdef __cplusplus
extern "C" {
#endif
void portModalBegin(void);
void portModalEnd(void);
int portModalActive(void);
#ifdef _WIN32
int portSlowStepBegin(const char *what, unsigned int seconds); /* WHAT: a literal; NULL for no step */
void portSlowStepEnd(int step);
/* The watchdog's: has a step begun or ended since the last call, or is one
 * within its time? *WHAT is that step, NULL when none is running. */
int portSlowStepProgress(const char **what);
/* A step past its time, as "building a shader, 61 s of 60"; "" for none. */
void portSlowStepOverdue(char *text, unsigned int size);
#else
static inline int portSlowStepBegin(const char *what, unsigned int seconds) { (void)what; (void)seconds; return -1; }
static inline void portSlowStepEnd(int step) { (void)step; }
#endif
#ifdef __cplusplus
}
class PortModalScope {
public:
    PortModalScope() { portModalBegin(); }
    ~PortModalScope() { portModalEnd(); }
    PortModalScope(const PortModalScope &)=delete;
    PortModalScope &operator=(const PortModalScope &)=delete;
};
class PortSlowStepScope {
public:
    PortSlowStepScope(const char *what, unsigned int seconds) : step_(portSlowStepBegin(what, seconds)) {}
    ~PortSlowStepScope() { portSlowStepEnd(step_); }
    PortSlowStepScope(const PortSlowStepScope &)=delete;
    PortSlowStepScope &operator=(const PortSlowStepScope &)=delete;
private:
    const int step_;
};
#endif
#endif
