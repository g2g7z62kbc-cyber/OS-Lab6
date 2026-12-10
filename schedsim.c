#include <limits.h>
#include <stdio.h>
#include <stdlib.h>

/* Comparator for First-Come, First-Served: sort by arrival time, then PID. */
static int cmp_fcfs(const void *a, const void *b) {
    const ProcessType *pa = (const ProcessType *)a;
    const ProcessType *pb = (const ProcessType *)b;

    if (pa->art != pb->art) {
        return (pa->art > pb->art) - (pa->art < pb->art);
    }
    return (pa->pid > pb->pid) - (pa->pid < pb->pid);
}

/* Comparator for Priority scheduling: higher pri first, then earlier art, then PID. */
static int cmp_priority(const void *a, const void *b) {
    const ProcessType *pa = (const ProcessType *)a;
    const ProcessType *pb = (const ProcessType *)b;

    if (pa->pri != pb->pri) {
        return (pb->pri > pa->pri) - (pb->pri < pa->pri);
    }
    if (pa->art != pb->art) {
        return (pa->art > pb->art) - (pa->art < pb->art);
    }
    return (pa->pid > pb->pid) - (pa->pid < pb->pid);
}

/* Helper to copy process array into a dynamically allocated working buffer. */
static ProcessType *clone_processes(const ProcessType plist[], int n) {
    ProcessType *copy = (ProcessType *)malloc((size_t)n * sizeof(ProcessType));
    if (copy == NULL) {
        perror("malloc failed");
        return NULL;
    }
    for (int i = 0; i < n; i++) {
        copy[i] = plist[i];
        copy[i].wt = 0;
        copy[i].tat = 0;
    }
    return copy;
}

/* Non-preemptive FCFS simulation respecting arrival times. */
void compute_fcfs(ProcessType plist[], int n) {
    if (n <= 0) {
        return;
    }

    ProcessType *proc = clone_processes(plist, n);
    if (proc == NULL) {
        return;
    }

    qsort(proc, (size_t)n, sizeof(ProcessType), cmp_fcfs);

    int t = 0;
    for (int i = 0; i < n; i++) {
        /* Wait for process arrival if CPU is idle. */
        if (t < proc[i].art) {
            t = proc[i].art;
        }
        proc[i].wt = t - proc[i].art;
        t += proc[i].bt;
        proc[i].tat = t - proc[i].art;
    }

    for (int i = 0; i < n; i++) {
        plist[i] = proc[i];
    }
    free(proc);
}

/* Priority scheduling simulation: order by priority/arrival/PID, then run with arrival awareness. */
void compute_priority(ProcessType plist[], int n) {
    if (n <= 0) {
        return;
    }

    ProcessType *proc = clone_processes(plist, n);
    if (proc == NULL) {
        return;
    }

    qsort(proc, (size_t)n, sizeof(ProcessType), cmp_priority);

    int t = 0;
    for (int i = 0; i < n; i++) {
        /* Advance clock if the selected process has not arrived yet. */
        if (t < proc[i].art) {
            t = proc[i].art;
        }
        proc[i].wt = t - proc[i].art;
        t += proc[i].bt;
        proc[i].tat = t - proc[i].art;
    }

    for (int i = 0; i < n; i++) {
        plist[i] = proc[i];
    }
    free(proc);
}

/* Preemptive SJF (SRTF): at each tick, run the arrived process with shortest remaining burst time. */
void findWaitingTimeSJF(ProcessType plist[], int n) {
    if (n <= 0) {
        return;
    }

    int *rem_bt = (int *)malloc((size_t)n * sizeof(int));
    if (rem_bt == NULL) {
        perror("malloc failed");
        return;
    }

    for (int i = 0; i < n; i++) {
        rem_bt[i] = plist[i].bt;
        plist[i].wt = 0;
        plist[i].tat = 0;
    }

    int completed = 0;
    int t = 0;

    while (completed < n) {
        int shortest = -1;
        int min_rem = INT_MAX;

        /* Consider only processes that have arrived by time t. */
        for (int i = 0; i < n; i++) {
            if (plist[i].art <= t && rem_bt[i] > 0 && rem_bt[i] < min_rem) {
                min_rem = rem_bt[i];
                shortest = i;
            }
        }

        if (shortest == -1) {
            t++;
            continue;
        }

        rem_bt[shortest]--;
        t++;

        if (rem_bt[shortest] == 0) {
            completed++;
            plist[shortest].tat = t - plist[shortest].art;
            plist[shortest].wt = plist[shortest].tat - plist[shortest].bt;
            if (plist[shortest].wt < 0) {
                plist[shortest].wt = 0;
            }
        }
    }

    free(rem_bt);
}

/* Round Robin simulation respecting process arrival times and time quantum. */
void compute_round_robin(ProcessType plist[], int n, int quantum) {
    if (n <= 0 || quantum <= 0) {
        return;
    }

    int *rem_bt = (int *)malloc((size_t)n * sizeof(int));
    if (rem_bt == NULL) {
        perror("malloc failed");
        return;
    }

    for (int i = 0; i < n; i++) {
        rem_bt[i] = plist[i].bt;
        plist[i].wt = 0;
        plist[i].tat = 0;
    }

    int completed = 0;
    int t = 0;

    while (completed < n) {
        int dispatched = 0;

        for (int i = 0; i < n; i++) {
            if (plist[i].art <= t && rem_bt[i] > 0) {
                dispatched = 1;
                if (rem_bt[i] > quantum) {
                    t += quantum;
                    rem_bt[i] -= quantum;
                } else {
                    t += rem_bt[i];
                    rem_bt[i] = 0;
                    completed++;
                    plist[i].tat = t - plist[i].art;
                    plist[i].wt = plist[i].tat - plist[i].bt;
                }
            }
        }

        /* If no arrived process could run this pass, jump to next arrival. */
        if (!dispatched) {
            int next_art = INT_MAX;
            for (int i = 0; i < n; i++) {
                if (rem_bt[i] > 0 && plist[i].art < next_art) {
                    next_art = plist[i].art;
                }
            }
            if (next_art != INT_MAX && next_art > t) {
                t = next_art;
            } else {
                t++;
            }
        }
    }

    free(rem_bt);
}

