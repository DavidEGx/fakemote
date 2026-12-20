// Consume only newly decoded reports so disconnects cannot fake a release.
static const char *steps[] = {
    "A", "B", "X", "Y", "LB", "RB", "LT fully", "RT fully",
    "Back (-)", "Start (+)", "Home (tap)", "Left stick click", "Right stick click",
    "D-pad Up", "D-pad Right", "D-pad Down", "D-pad Left",
    "Left stick LEFT", "Left stick RIGHT", "Left stick UP", "Left stick DOWN",
    "Right stick LEFT", "Right stick RIGHT", "Right stick UP", "Right stick DOWN",
    "L4", "R4", "Square", "Star", "A after reconnect"
};
enum { FIRST_AXIS=17, FIRST_EXTRA=25, STEP_COUNT=sizeof steps / sizeof steps[0],
       RECONNECT=STEP_COUNT-1 };
static unsigned excursion;

static bool stick_step(unsigned index)
{
    return index>=FIRST_AXIS && index<FIRST_EXTRA;
}
static unsigned step, seen;
static bool held, removed;
static Pad peak;

static void guide(Receiver *r, bool restart, bool skip)
{
    if (restart) {
        removed=false;
        step=seen=0;
        held=false;
        log_event(r,"guide restarted");
        return;
    }
    if (step>=STEP_COUNT) return;
    if (skip && step==RECONNECT) {
        log_event(r,"skip reconnect");
        step++;
        return;
    }
    int fd=r->fd;
    unsigned valid=r->valid;
    Pad pad=r->pad;
    if (fd==-1 || !valid) {
        if (step==RECONNECT && fd==-1 && !strcmp(r->status,"No receiver") && !removed) {
            removed=true;
            log_event(r,"receiver removed");
        }
        seen=0;
        held=false;
        return;
    }
    if (step==RECONNECT && !removed) return;
    if (skip) {
        log_event(r,"skip %s",steps[step++]);
        held=false;
        seen=valid;
        return;
    }
    if (seen==valid) return;
    seen=valid;
    if (stick_step(step)) {
        // Measure all four fields without assuming axis order or polarity.
        unsigned distance=0;
        for (int i=0;i<4;i++) {
            int delta=pad.axis[i]-(fd>=32 ? 127 : 0);
            unsigned magnitude=delta<0 ? -delta : delta;
            if (magnitude>distance) distance=magnitude;
        }
        if (distance>=(fd>=32 ? 90u : 23000u) && (!held || distance>excursion)) {
            held=true;
            excursion=distance;
            peak=pad;
        } else if (held && distance<=(fd>=32 ? 20u : 5100u)) {
            log_event(r,"move %s peak=%d,%d,%d,%d center=%d,%d,%d,%d",steps[step++],
                   peak.axis[0],peak.axis[1],peak.axis[2],peak.axis[3],
                   pad.axis[0],pad.axis[1],pad.axis[2],pad.axis[3]);
            held=false;
        }
        return;
    }
    if (pad.buttons || (fd>=32 && pad.hat!=15) || pad.lt || pad.rt) {
        if (!held || pad.lt+pad.rt > peak.lt+peak.rt) peak=pad;
        held=true;
    } else if (held) {
        log_event(r,"map %s buttons=%04x hat=%u trigger8=%u trigger9=%u",
               steps[step++],peak.buttons,peak.hat,peak.lt,peak.rt);
        held=false;
    }
}

// The first physical A press selects player one, independent of USB order.
static int first=-1, player;
static unsigned warning_until;
static bool single;

static int active_slot(void)
{
    return first<0 ? 0 : first^player;
}

static void session(bool restart, bool skip, bool solo)
{
    // With both handles gone, there is no reliable way to identify a pad.
    if (!single && first>=0 && step<STEP_COUNT && ports[0].fd==-1 && ports[1].fd==-1) {
        log_event(NULL,"both receivers lost, reselect players");
        restart=true;
    }
    if (restart) {
        first=-1;
        player=0;
        single=false;
        warning_until=0;
        guide(&ports[0],true,false);
        return;
    }
    if (first<0) {
        if (solo) single=true;
        if (!single && (ports[0].fd==-1 || ports[1].fd==-1)) return;
        for (int i=0;i<2;i++) {
            Receiver *r=&ports[i];
            unsigned a=r->fd>=32 ? 1 : 0x1000;
            if (r->activity && r->pad.buttons==a) {
                first=i;
                log_event(r,"P1 begins id=%d single=%d",r->fd,single);
                break;
            }
        }
        if (first<0) return;
    }
    if (step==STEP_COUNT) return;
    Receiver *r=&ports[active_slot()];
    Receiver *other=&ports[1-active_slot()];
    if (other->activity && now>=warning_until) {
        log_event(other,"ignored input during P%d step %u",player+1,step+1);
        warning_until=now+1200;
    }
    guide(r,false,skip);
    if (step==STEP_COUNT) {
        log_event(r,"P%d complete",player+1);
        if (!player && !single) {
            player=1;
            step=0;
            held=removed=false;
            seen=other->valid;
            warning_until=0;
            log_event(other,"P2 begins id=%d",other->fd);
        }
    }
}
