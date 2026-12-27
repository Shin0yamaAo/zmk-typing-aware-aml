// SPDX-License-Identifier: MIT
/* Exercise the actual processor and controller with listener-indexed reports. */
#define main existing_tests
#include "rig.c"
#undef main

static void report_event(unsigned id, int code, int value, bool sync) {
    struct zmk_input_processor_state ctx = {id};
    struct input_event e = {code >= 100 ? INPUT_EV_KEY : INPUT_EV_REL, code, value, sync};
    struct input_event copy = e;
    assert(observer.handle_event(NULL, &e, TAA_TARGET_LAYER, TAA_TIMEOUT_MS, &ctx) == 0);
    assert(!memcmp(&e, &copy, sizeof e));
}
static void work(void) { taa_layer_work_cb(NULL); }
static void signal_event(enum taa_signal what) {
    taa_handle_sample((struct taa_sample){.what=what});
}
static void motion(void) {
    const int ends[] = {INPUT_REL_WHEEL, INPUT_REL_HWHEEL, 27, 100, 104, 105, INPUT_REL_Y};
    for (unsigned c=0; c<ARRAY_SIZE(ends); ++c) for (int value=0; value<=1; ++value) {
        restart();
        report_event(1, INPUT_REL_X, 48, false);
        assert(session.phase==TAA_PHASE_MONITORING);
        report_event(1, ends[c], value, true);
        assert(session.phase==TAA_PHASE_ACTIVATION_PENDING && !session.moving);
        work(); assert(visible);
        signal_event(TAA_SIGNAL_EXIT_MATCH);
        clock_ms=150;
        report_event(1, INPUT_REL_X, 0, true);
        work(); assert(!visible);
        restart();
        report_event(1, INPUT_REL_X, 48, false);
        report_event(2, ends[c], 0, true);
        report_event(1, INPUT_REL_X, 0, true);
        work(); assert(!visible);
        restart();
        report_event(1, ends[c], 0, true);
        report_event(1, ends[c], 1, true);
        work(); assert(!visible);
    }
    for (int elapsed=99; elapsed<=100; ++elapsed) {
        restart();
        report_event(1, INPUT_REL_X, 48, false);
        clock_ms+=elapsed; report_event(1, 27, 0, true);
        work(); assert(visible==(elapsed==99));
        restart();
        report_event(1, INPUT_REL_X, 47, false);
        report_event(1, INPUT_REL_WHEEL, 1, true);
        assert(session.phase==TAA_PHASE_MONITORING);
        clock_ms+=elapsed; report_event(1, INPUT_REL_X, 1, false);
        report_event(1, 100, 1, true);
        work(); assert(visible==(elapsed==99));
    }
    restart();
    report_event(1, INPUT_REL_X, 47, true);
    report_event(1, INPUT_REL_X, 20, false);
    report_event(2, INPUT_REL_HWHEEL, 1, true);
    report_event(1, INPUT_REL_Y, 0, true); work(); assert(!visible);
    report_event(1, INPUT_REL_X, 1, true); work(); assert(visible);
    restart();
    report_event(1, INPUT_REL_X, 47, true);
    report_event(2, INPUT_REL_X, 1, true); work(); assert(!visible);
    report_event(1, INPUT_REL_X, 1, true); work(); assert(!visible);
    restart();
    report_event(1, INPUT_REL_X, 48, false);
    report_event(1, INPUT_REL_X, -18, false);
    report_event(1, INPUT_REL_Y, 38, false);
    report_event(1, 27, 0, true); work(); assert(visible);
    restart();
    report_event(1, INPUT_REL_X, 48, false);
    signal_event(TAA_SIGNAL_KEYCODE_PRESS);
    clock_ms+=50; report_event(1, INPUT_REL_WHEEL, 0, true);
    work(); assert(visible==!profile.delay);
    restart(); signal_event(TAA_SIGNAL_KEYCODE_PRESS);
    clock_ms+=49; report_event(1, INPUT_REL_X, 48, false);
    report_event(1, 27, 1, true); work(); assert(visible==!profile.delay);
    if (profile.delay) {
        ++clock_ms;
        report_event(1, INPUT_REL_X, 48, false);
        report_event(1, INPUT_REL_WHEEL, 1, true); work(); assert(visible);
    }
    restart(); manual(NULL);
    report_event(1, INPUT_REL_X, 48, false); report_event(1, 27, 1, true);
    work(); assert(visible && session.phase==TAA_PHASE_MONITORING);
    restart(); enter(); int64_t end=session.end; ++clock_ms;
    report_event(1,27,1,true); report_event(1,INPUT_REL_WHEEL,0,true);
    assert(session.end==end);
}
static void button(unsigned source, int n, bool down) {
    report_event(source,100+n,down,true);
}
static void drag(void) {
    for (int same=0;same<2;++same) for(int reverse=0;reverse<2;++reverse)
    for (int bit=0;bit<5;++bit) {
        unsigned other=same?1:2;
        restart(); clock_ms=0; enter();
        clock_ms=1; button(1,bit,true);
        clock_ms=2; button(other,bit,true);
        clock_ms=3; button(reverse?other:1,bit,false);
        assert(session.held==(profile.drag_hold?(1u<<bit):0));
        clock_ms=30004; work();
        assert(visible==(profile.drag_hold || !profile.idle));
        button(3,bit,false);
        assert(!!session.held==profile.drag_hold);
        clock_ms=61000; work();
        assert(visible==(profile.drag_hold || !profile.idle));
        button(reverse?1:other,bit,false); assert(!session.held);
        if (visible && profile.idle) {
            assert(due==91000);
            clock_ms=90999; work(); assert(visible);
            clock_ms=91000; work(); assert(!visible);
        }
        if (!profile.idle) {clock_ms+=1000000; work();assert(visible && !session.end);}
    }
    restart(); button(1,0,true); button(2,0,true); work(); assert(!visible);
    enter(); button(1,0,false);
    signal_event(TAA_SIGNAL_EXIT_MATCH); assert(!visible && !!session.held==profile.drag_hold);
    clock_ms+=50; enter(); clock_ms+=60000; work();
    assert(visible==(profile.drag_hold || !profile.idle));
    button(2,0,false); assert(!session.held);
    restart(); enter(); button(1,4,true); button(1,4,true);
    manual(NULL); button(1,4,false); signal_event(TAA_SIGNAL_EXIT_MATCH);
    clock_ms+=60000; work(); assert(visible && session.phase==TAA_PHASE_MONITORING);
    button(1,4,false); assert(!session.held);
    restart(); enter();
    report_event(1,100,1,false); report_event(1,100,1,false);
    report_event(1,27,0,true); button(1,0,false); assert(!session.held);
    button(1,0,false); assert(!session.held);
    button(1,0,true); button(1,0,true);
    report_event(1,100,0,false); report_event(1,100,0,true);
    assert(!!session.held==profile.drag_hold);
    button(1,0,false); assert(!session.held);
    button(1,4,true); button(2,0,true); button(1,4,false);
    assert(session.held==(profile.drag_hold?1:0));
    clock_ms+=60000; work(); button(255,0,false);
    assert(!!session.held==profile.drag_hold);
    button(2,0,false); assert(!session.held);
    if (profile.drag_hold) {
        restart();
        for(unsigned n=0;n<UINT16_MAX+2u;n++) button(255,0,true);
        assert(session.buttons[255].count[0]==UINT16_MAX && session.held);
        restart(); assert(!session.held && !session.buttons[255].count[0]);
    }
}
/* ZMK collects one set and one clear per button, then applies them at sync. */
static void button_frames(void) {
    const int tails[] = {27, INPUT_REL_WHEEL, INPUT_REL_HWHEEL, INPUT_REL_X, INPUT_REL_Y};
    for (unsigned count=0; count<=2; ++count) for (int first=0; first<=1; ++first)
    for (int bit=0; bit<5; ++bit) {
        restart(); clock_ms=0; enter();
        for (unsigned n=0; n<count; ++n) button(1,bit,true);
        unsigned initial = profile.drag_hold ? count : 0;
        clock_ms=1;
        report_event(1,100+bit,first,false);
        assert(session.buttons[1].count[bit]==initial);
        assert(session.held==(initial ? 1u<<bit : 0));
        report_event(1,100+bit,!first,true);
        assert(session.buttons[1].count[bit]==initial);
        assert(session.held==(initial ? 1u<<bit : 0));
        clock_ms=30001; work();
        assert(visible==(!profile.idle || initial!=0));
    }
    for (unsigned n=0; n<ARRAY_SIZE(tails); ++n) {
        restart(); clock_ms=0; enter();
        report_event(1,100,1,false); report_event(1,100,1,false);
        assert(!session.buttons[1].count[0] && !session.held);
        clock_ms=1; report_event(1,tails[n],0,true);
        assert(session.buttons[1].count[0]==profile.drag_hold);
        clock_ms=2; report_event(1,100,0,false); report_event(1,100,0,false);
        assert(session.buttons[1].count[0]==profile.drag_hold);
        report_event(2,tails[n],0,true);
        assert(!!session.held==profile.drag_hold);
        clock_ms=30002; work();
        assert(visible==(profile.drag_hold || !profile.idle));
        clock_ms=40000; report_event(1,tails[n],0,true);
        assert(!session.held && !session.buttons[1].count[0]);
        if (profile.drag_hold && profile.idle) {
            assert(visible && due==70000 && session.end==70000);
            ++clock_ms; report_event(1,tails[n],0,true);
            assert(session.end==70000);
            clock_ms=69999; work(); assert(visible);
            clock_ms=70000; work(); assert(!visible);
        } else {
            assert(visible==!profile.idle && !session.end);
        }
    }
    restart(); enter();
    report_event(1,100,1,false);
    clock_ms+=30001; work();
    assert(visible==!profile.idle); /* An incomplete press cannot pin AML forever. */
    report_event(1,27,0,true);
    assert(visible==!profile.idle && !!session.held==profile.drag_hold);
    button(1,0,false); assert(!session.held);
    restart(); enter(); button(1,0,true); button(2,0,true);
    report_event(1,100,0,false); report_event(1,101,1,false);
    button(3,0,false); button(2,0,false);
    assert(session.held==(profile.drag_hold ? 1u : 0));
    report_event(1,27,0,true);
    assert(session.held==(profile.drag_hold ? 2u : 0));
    report_event(1,101,0,false);
    signal_event(TAA_SIGNAL_EXIT_MATCH);
    assert(!visible && !!session.held==profile.drag_hold);
    clock_ms+=50; enter(); clock_ms+=30001; work();
    assert(visible==(profile.drag_hold || !profile.idle));
    manual(NULL); report_event(1,27,0,true); clock_ms+=30001; work();
    assert(!session.held && visible && session.phase==TAA_PHASE_MONITORING);
    if (profile.drag_hold) {
        restart(); session.buttons[1].count[0]=UINT16_MAX; session.held=1;
        report_event(1,100,0,false); button(1,0,true);
        assert(session.buttons[1].count[0]==UINT16_MAX && session.held);
    }
    printf("PASS button report commit guard=%u timeout=%u drag=%d\n",
           profile.delay,profile.idle,profile.drag_hold);
}

int main(void) {
    motion(); drag(); button_frames();
    printf("PASS mixed + multi-hold guard=%u timeout=%u drag=%d\n",
           profile.delay,profile.idle,profile.drag_hold);
}
