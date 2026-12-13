package com.rederball.game;

import android.os.Bundle;
import android.os.Handler;
import android.os.Looper;
import android.view.View;
import android.widget.FrameLayout;
import android.widget.ImageView;
import android.widget.LinearLayout;
import android.widget.TextView;

import androidx.appcompat.app.AppCompatActivity;

/**
 * REDER BALL — الواجهة الرئيسية: مقدمة سينمائية ← اختيار الأندية ← المباراة.
 * الصوت: تعليق عربي اصطناعي (TTS) + أصوات ملعب مولّدة.
 */
public class MainActivity extends AppCompatActivity implements GameSurfaceView.Listener {

    private GameSurfaceView game;
    private TouchControlsView controls;
    private TextView scoreText, clockText, commentaryBar, teamHint, resultScore, resultTitle;
    private ImageView badgeHome, badgeAway;
    private View introPanel, teamPanel, resultPanel, hudTop;
    private LinearLayout teamGrid;
    private CommentaryManager commentary;

    private int homeIdx = 0, awayIdx = 1;
    private boolean pickingHome = true;
    private int lastA = 0, lastB = 0;
    private boolean matchOver = false;
    private final Handler ui = new Handler(Looper.getMainLooper());

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);
        setContentView(R.layout.activity_main);

        game = new GameSurfaceView(this);
        game.setListener(this);
        FrameLayout matchContainer = findViewById(R.id.matchContainer);
        matchContainer.addView(game, new FrameLayout.LayoutParams(
                FrameLayout.LayoutParams.MATCH_PARENT, FrameLayout.LayoutParams.MATCH_PARENT));

        controls = new TouchControlsView(this, game.input);
        FrameLayout root = findViewById(R.id.rootLayout);
        root.addView(controls, new FrameLayout.LayoutParams(
                FrameLayout.LayoutParams.MATCH_PARENT, FrameLayout.LayoutParams.MATCH_PARENT));
        controls.setVisibility(View.GONE);

        scoreText = findViewById(R.id.scoreText);
        clockText = findViewById(R.id.clockText);
        commentaryBar = findViewById(R.id.commentaryBar);
        teamHint = findViewById(R.id.teamHint);
        resultScore = findViewById(R.id.resultScore);
        resultTitle = findViewById(R.id.resultTitle);
        badgeHome = findViewById(R.id.badgeHome);
        badgeAway = findViewById(R.id.badgeAway);
        introPanel = findViewById(R.id.introPanel);
        teamPanel = findViewById(R.id.teamPanel);
        resultPanel = findViewById(R.id.resultPanel);
        hudTop = findViewById(R.id.hudTop);
        teamGrid = findViewById(R.id.teamGrid);

        hudTop.setVisibility(View.GONE);
        commentaryBar.setVisibility(View.GONE);

        commentary = new CommentaryManager(this);

        // زر البداية (المقدمة السينمائية)
        findViewById(R.id.startBtn).setOnClickListener(v -> {
            introPanel.setVisibility(View.GONE);
            teamPanel.setVisibility(View.VISIBLE);
            buildTeamGrid();
        });
        findViewById(R.id.rematchBtn).setOnClickListener(v -> startMatch());
        findViewById(R.id.menuBtn).setOnClickListener(v -> {
            resultPanel.setVisibility(View.GONE);
            hudTop.setVisibility(View.GONE);
            commentaryBar.setVisibility(View.GONE);
            controls.setVisibility(View.GONE);
            introPanel.setVisibility(View.VISIBLE);
        });

        // عناوين الأندية للتعليق
        commentary.setTeams(Teams.ALL[homeIdx].name, Teams.ALL[awayIdx].name);
    }

    // ==================== اختيار الأندية ====================
    private void buildTeamGrid() {
        teamGrid.removeAllViews();
        pickingHome = true;
        teamHint.setText("اختر فريقك أولاً");
        LinearLayout row = null;
        for (int i = 0; i < Teams.ALL.length; i++) {
            if (i % 3 == 0) {
                row = new LinearLayout(this);
                row.setOrientation(LinearLayout.HORIZONTAL);
                teamGrid.addView(row);
            }
            final int idx = i;
            Teams.Club club = Teams.ALL[i];
            LinearLayout card = new LinearLayout(this);
            card.setOrientation(LinearLayout.VERTICAL);
            card.setGravity(android.view.Gravity.CENTER);
            int pad = dp(10);
            card.setPadding(pad, pad, pad, pad);
            card.setBackgroundColor(0x33FFFFFF);

            ImageView badge = new ImageView(this);
            badge.setImageBitmap(Teams.badge(club, dp(72)));
            badge.setScaleType(ImageView.ScaleType.CENTER_INSIDE);
            card.addView(badge);

            TextView name = new TextView(this);
            name.setText(club.name);
            name.setTextColor(0xFFFFFFFF);
            name.setTextSize(12);
            name.setGravity(android.view.Gravity.CENTER);
            card.addView(name);

            LinearLayout.LayoutParams lp = new LinearLayout.LayoutParams(
                    0, LinearLayout.LayoutParams.WRAP_CONTENT, 1f);
            lp.setMargins(dp(4), dp(4), dp(4), dp(4));
            card.setLayoutParams(lp);
            row.addView(card);

            card.setOnClickListener(v -> {
                if (pickingHome) {
                    homeIdx = idx;
                    pickingHome = false;
                    teamHint.setText("اختر فريق المنافس — " + club.name + " ✓");
                } else {
                    awayIdx = idx == homeIdx ? (idx + 1) % Teams.ALL.length : idx;
                    startMatch();
                }
            });
        }
    }

    // ==================== بدء المباراة ====================
    private void startMatch() {
        matchOver = false;
        lastA = lastB = 0;
        teamPanel.setVisibility(View.GONE);
        resultPanel.setVisibility(View.GONE);
        introPanel.setVisibility(View.GONE);
        hudTop.setVisibility(View.VISIBLE);
        commentaryBar.setVisibility(View.VISIBLE);
        controls.setVisibility(View.VISIBLE);
        controls.bringToFront();

        Teams.Club h = Teams.ALL[homeIdx], a = Teams.ALL[awayIdx];
        badgeHome.setImageBitmap(Teams.badge(h, dp(46)));
        badgeAway.setImageBitmap(Teams.badge(a, dp(46)));
        scoreText.setText("0  -  0");
        clockText.setText("00:00");
        commentary.setTeams(h.name, a.name);
        game.restartMatch(homeIdx, awayIdx);
        commentaryBar.setText("انطلاق المباراة: " + h.name + " ضد " + a.name);
    }

    // ==================== callbacks من المحرّك ====================
    @Override
    public void onHud(int scoreA, int scoreB, float clock, int state, int half) {
        final int a = scoreA, b = scoreB;
        final float cl = clock;
        final int st = state, hf = half;
        ui.post(() -> {
            if (matchOver) return;
            lastA = a; lastB = b;
            scoreText.setText(a + "  -  " + b);
            int secs = (int) cl % 300;
            clockText.setText(String.format(java.util.Locale.US, "%02d:%02d  ش%d",
                    secs / 60, secs % 60, hf));
            if (st == Engine.STATE_GOAL) commentaryBar.setText("⚽ هدف!");
            else if (st == Engine.STATE_KICKOFF) commentaryBar.setText("استئناف اللعب...");
            else if (st == Engine.STATE_HALFTIME) commentaryBar.setText("نهاية الشوط...");
        });
    }

    @Override
    public void onGameEvent(int type, int team, int player, float power) {
        ui.post(() -> {
            commentary.onEvent(type, team, player, lastA, lastB, power);
            if (type == Engine.EV_GOAL) commentaryBar.setText("⚽ هدف رائع! " +
                    (team == 0 ? Teams.ALL[homeIdx].name : Teams.ALL[awayIdx].name));
            else if (type == Engine.EV_SHOT && power > 0.7f)
                commentaryBar.setText("تسديدة قوية نحو المرمى!");
            else if (type == Engine.EV_SAVE) commentaryBar.setText("تصدّي مذهل من الحارس!");
            else if (type == Engine.EV_TACKLE) commentaryBar.setText("تدخل نظيف!");
            else if (type == Engine.EV_POST) commentaryBar.setText("القائم! ما أشدّ الحظ");
            else if (type == Engine.EV_SKILL) commentaryBar.setText("مراوغة ساحرة!");
            else if (type == Engine.EV_FULLTIME && !matchOver) {
                matchOver = true;
                showResult();
            }
        });
    }

    private void showResult() {
        controls.setVisibility(View.GONE);
        resultPanel.setVisibility(View.VISIBLE);
        resultPanel.bringToFront();
        String verdict = lastA > lastB ? "فوز " + Teams.ALL[homeIdx].name :
                         lastB > lastA ? "فوز " + Teams.ALL[awayIdx].name : "تعادل";
        resultTitle.setText("صافرة النهاية — " + verdict);
        resultScore.setText(lastA + "  -  " + lastB);
    }

    private int dp(int v) { return (int) (v * getResources().getDisplayMetrics().density); }

    // ==================== دورة الحياة ====================
    @Override protected void onResume() { super.onResume(); game.onResume(); }
    @Override protected void onPause() { game.onPause(); super.onPause(); }
    @Override protected void onDestroy() {
        commentary.shutdown();
        game.shutdown();
        super.onDestroy();
    }
}
