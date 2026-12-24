/* A single worker shares a versioned weather snapshot between LVGL and MCP.
 * Never wait on the network or take the display lock in this module. */
#include "ces_weather.h"
#include "weather/store.h"
#include <pthread.h>
#include <spawn.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
#include <sys/wait.h>
#include <errno.h>

extern char **environ;
extern const unsigned char ces_forecast[], ces_stations[];
extern const size_t ces_stations_size;

const char *const ces_places[WEATHER_PLACES] = {
    "auto", "Las Vegas", "Los Angeles", "New York", "San Francisco", "Hangzhou",
    "Shenzhen", "Shanghai", "Beijing", "Guangzhou", "Tokyo", "London"
};

static pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t changed = PTHREAD_COND_INITIALIZER;
static cJSON *snapshot;
static unsigned revision = 1;
static bool busy;
static int place;
static time_t refresh_at;

static void notify(void)
{
    ++revision;
    pthread_cond_broadcast(&changed);
}

/* Script and station data are compiled into the executable. No shell, no user input. */
static FILE *start_helper(int target, pid_t *pid)
{
    FILE *stations = tmpfile();
    int fd[2];
    if (!stations) return NULL;
    if (fwrite(ces_stations, 1, ces_stations_size, stations) != ces_stations_size ||
        fseek(stations, 0, SEEK_SET) != 0 || pipe(fd) != 0) {
        fclose(stations);
        return NULL;
    }

    char *argv[] = {"python3", "-I", "-c", (char *)ces_forecast, (char *)ces_places[target], NULL};
    posix_spawn_file_actions_t actions;
    int err = posix_spawn_file_actions_init(&actions);
    if (!err) {
        err = posix_spawn_file_actions_adddup2(&actions, fileno(stations), STDIN_FILENO) ||
              posix_spawn_file_actions_adddup2(&actions, fd[1], STDOUT_FILENO) ||
              posix_spawn_file_actions_addclose(&actions, fd[0]) ||
              posix_spawn_file_actions_addclose(&actions, fd[1]) ||
              posix_spawn(pid, "/usr/bin/python3", &actions, NULL, argv, environ);
        posix_spawn_file_actions_destroy(&actions);
    }
    fclose(stations);
    close(fd[1]);
    FILE *stream = err ? NULL : fdopen(fd[0], "r");
    if (!stream) close(fd[0]);
    return stream;
}

static void *fetch(void *arg)
{
    (void)arg;
    for (;;) {
        pthread_mutex_lock(&lock);
        int target = place;
        pthread_mutex_unlock(&lock);

        pid_t pid = -1;
        FILE *stream = start_helper(target, &pid);
        char line[8192];
        bool valid = false;
        while (stream && fgets(line, sizeof(line), stream)) {
            cJSON *next = cJSON_Parse(line);
            if (!cJSON_IsObject(next)) {
                cJSON_Delete(next);
                continue;
            }
            pthread_mutex_lock(&lock);
            if (target == place) {
                bool success = cJSON_HasObjectItem(next, "current");
                if (success || !cJSON_HasObjectItem(snapshot, "current")) {
                    cJSON_Delete(snapshot);
                    snapshot = next;
                    next = NULL;
                } else {
                    cJSON_DeleteItemFromObject(snapshot, "stale");
                    cJSON_AddBoolToObject(snapshot, "stale", true);
                }
                valid = success && !cJSON_IsTrue(cJSON_GetObjectItem(snapshot, "stale"));
                notify();
            }
            pthread_mutex_unlock(&lock);
            cJSON_Delete(next);
        }
        if (stream) fclose(stream);
        if (pid > 0) {
            while (waitpid(pid, NULL, 0) < 0 && errno == EINTR) {}
        }
        pthread_mutex_lock(&lock);
        if (target == place) {
            if (!valid && snapshot && cJSON_HasObjectItem(snapshot, "current")) {
                cJSON_DeleteItemFromObject(snapshot, "stale");
                cJSON_AddBoolToObject(snapshot, "stale", true);
            }
            time_t now = time(NULL);
            /* Also rotate at the hour boundary, with a per-device stagger. */
            time_t until_hour = 3600 - now % 3600 + getpid() % 45;
            refresh_at = now + (valid ? (until_hour < 900 ? until_hour : 900) : 60);
            busy = false;
            notify();
            pthread_mutex_unlock(&lock);
            return NULL;
        }
        pthread_mutex_unlock(&lock); /* A city change superseded this request. */
    }
}

int weather_place(void)
{
    pthread_mutex_lock(&lock);
    int id = place;
    pthread_mutex_unlock(&lock);
    return id;
}

void weather_request(int target, bool force)
{
    pthread_mutex_lock(&lock);
    if (target >= 0 && target < WEATHER_PLACES && target != place) {
        place = target;
        cJSON_Delete(snapshot);
        snapshot = NULL;
        refresh_at = 0;
        notify();
    }
    time_t now = time(NULL);
    if (!busy && (force || now >= refresh_at || refresh_at - now > 900)) {
        busy = true;
        pthread_t worker;
        if (pthread_create(&worker, NULL, fetch, NULL) == 0) {
            pthread_detach(worker);
        } else {
            busy = false;
            refresh_at = now + 60;
        }
        notify();
    }
    pthread_mutex_unlock(&lock);
}

static cJSON *copy_locked(void)
{
    cJSON *obj = snapshot ? cJSON_Duplicate(snapshot, true) : cJSON_CreateObject();
    if (!obj) return NULL;
    bool ok = cJSON_HasObjectItem(obj, "current");
    if (ok) {
        const cJSON *stamp = cJSON_GetObjectItem(obj, "fetched");
        double age = stamp ? difftime(time(NULL), (time_t)stamp->valuedouble) : -1;
        if (age < 0 || age >= 12 * 3600) {
            cJSON_Delete(obj);
            obj = cJSON_CreateObject();
            if (!obj) return NULL;
            ok = false;
        } else if (age >= 1800) {
            cJSON_DeleteItemFromObject(obj, "stale");
            cJSON_AddBoolToObject(obj, "stale", true);
        }
    }
    if (!ok && !cJSON_HasObjectItem(obj, "error")) {
        cJSON_AddStringToObject(obj, "error", busy ? "loading" : "unavailable");
    }
    cJSON_AddBoolToObject(obj, "ok", ok);
    cJSON_AddBoolToObject(obj, "loading", busy);
    return obj;
}

cJSON *weather_snapshot(unsigned *seen)
{
    pthread_mutex_lock(&lock);
    cJSON *obj = *seen == revision ? NULL : copy_locked();
    if (obj) *seen = revision;
    pthread_mutex_unlock(&lock);
    return obj;
}

cJSON *ces_weather_report(CES_WEATHER_VIEW view)
{
    weather_request(-1, false);
    struct timespec deadline;
    clock_gettime(CLOCK_REALTIME, &deadline);
    deadline.tv_sec += 5;
    pthread_mutex_lock(&lock);
    int target = place;
    const char *key = view == CES_HISTORY ? "history" : view == CES_FORECAST ? "forecast" : "hourly";
    while (busy && target == place) {
        const cJSON *stamp = cJSON_GetObjectItem(snapshot, "fetched");
        if (cJSON_HasObjectItem(snapshot, key) && stamp &&
            difftime(time(NULL), (time_t)stamp->valuedouble) < 900 &&
            !cJSON_IsTrue(cJSON_GetObjectItem(snapshot, "stale"))) break;
        if (pthread_cond_timedwait(&changed, &lock, &deadline)) break;
    }
    cJSON *obj = copy_locked();
    pthread_mutex_unlock(&lock);
    if (!obj) return NULL;
    if (view != CES_HISTORY) {
        cJSON_DeleteItemFromObject(obj, "history");
        cJSON_DeleteItemFromObject(obj, "station");
        cJSON_DeleteItemFromObject(obj, "distance_km");
        cJSON_DeleteItemFromObject(obj, "history_source");
    }
    if (view != CES_HOURLY) cJSON_DeleteItemFromObject(obj, "hourly");
    if (view != CES_FORECAST) cJSON_DeleteItemFromObject(obj, "forecast");
    bool available = cJSON_HasObjectItem(obj, key);
    cJSON_AddBoolToObject(obj, "series_available", available);
    if (available) cJSON_DeleteItemFromObject(obj, "loading");
    return obj;
}
