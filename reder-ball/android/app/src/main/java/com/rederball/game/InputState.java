package com.rederball.game;

/** حالة تحكم مشتركة بين شاشة اللمس والمحرّك (volatile للقراءة من GL thread). */
public final class InputState {
    public volatile float moveX = 0, moveY = 0;      // عصا اتجاه -1..1
    public volatile boolean shoot = false;            // مضغوظة الآن
    public volatile float shootPower = 0;             // قوة الشحن 0..1
    public volatile boolean pass = false, skill = false, tackle = false, sprint = false;
    public volatile boolean switchPlayer = false;

    /** أزرار اللحظي (تُستهلك بعد القراءة). */
    public boolean consumePass() { boolean v = pass; pass = false; return v; }
    public boolean consumeSkill() { boolean v = skill; skill = false; return v; }
    public boolean consumeSwitch() { boolean v = switchPlayer; switchPlayer = false; return v; }
}
