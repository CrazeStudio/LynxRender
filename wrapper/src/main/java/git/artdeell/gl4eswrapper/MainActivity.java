package git.artdeell.gl4eswrapper;

import com.crazestudio.lynxrender.R;

import android.os.Bundle;
import android.view.Gravity;
import android.view.ViewGroup;
import android.widget.LinearLayout;
import android.widget.ScrollView;
import android.widget.TextView;

import androidx.appcompat.app.AppCompatActivity;

import com.google.android.material.appbar.MaterialToolbar;
import com.google.android.material.button.MaterialButton;
import com.google.android.material.card.MaterialCardView;
import com.google.android.material.color.MaterialColors;

/** Small companion screen for the installable FCL renderer plugin. */
public class MainActivity extends AppCompatActivity {
    private int dp(float value) {
        return (int) (value * getResources().getDisplayMetrics().density + 0.5f);
    }

    private TextView text(String value, float sizeSp, int color) {
        TextView view = new TextView(this);
        view.setText(value);
        view.setTextSize(sizeSp);
        view.setTextColor(color);
        return view;
    }

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);

        int onSurface = MaterialColors.getColor(this, com.google.android.material.R.attr.colorOnSurface, 0);
        int onPrimary = MaterialColors.getColor(this, com.google.android.material.R.attr.colorOnPrimaryContainer, 0);
        int primaryContainer = MaterialColors.getColor(this, com.google.android.material.R.attr.colorPrimaryContainer, 0);
        int secondary = MaterialColors.getColor(this, com.google.android.material.R.attr.colorSecondary, 0);
        int surface = MaterialColors.getColor(this, com.google.android.material.R.attr.colorSurface, 0);

        LinearLayout page = new LinearLayout(this);
        page.setOrientation(LinearLayout.VERTICAL);
        page.setBackgroundColor(surface);

        MaterialToolbar toolbar = new MaterialToolbar(this);
        toolbar.setTitle(R.string.app_name);
        toolbar.setTitleTextColor(onSurface);
        toolbar.setNavigationIcon(R.drawable.ic_lynxrender);
        toolbar.setNavigationIconTint(secondary);
        page.addView(toolbar, new LinearLayout.LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT, dp(64)));

        ScrollView scroll = new ScrollView(this);
        LinearLayout content = new LinearLayout(this);
        content.setOrientation(LinearLayout.VERTICAL);
        content.setPadding(dp(20), dp(12), dp(20), dp(24));
        scroll.addView(content);
        page.addView(scroll, new LinearLayout.LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT, 0, 1));

        MaterialCardView hero = new MaterialCardView(this);
        hero.setCardBackgroundColor(primaryContainer);
        hero.setRadius(dp(28));
        hero.setCardElevation(0);
        hero.setUseCompatPadding(false);
        LinearLayout heroContent = new LinearLayout(this);
        heroContent.setOrientation(LinearLayout.VERTICAL);
        heroContent.setGravity(Gravity.CENTER_VERTICAL);
        heroContent.setPadding(dp(24), dp(28), dp(24), dp(28));
        TextView eyebrow = text("RENDERER PLUGIN", 12, onPrimary);
        eyebrow.setLetterSpacing(0.12f);
        heroContent.addView(eyebrow);
        TextView title = text("LynxRender", 32, onPrimary);
        title.setTypeface(title.getTypeface(), android.graphics.Typeface.BOLD);
        LinearLayout.LayoutParams titleParams = new LinearLayout.LayoutParams(
                ViewGroup.LayoutParams.WRAP_CONTENT, ViewGroup.LayoutParams.WRAP_CONTENT);
        titleParams.topMargin = dp(8);
        heroContent.addView(title, titleParams);
        TextView subtitle = text("LTW graphics backend for Minecraft launchers", 15, onPrimary);
        LinearLayout.LayoutParams subtitleParams = new LinearLayout.LayoutParams(
                ViewGroup.LayoutParams.WRAP_CONTENT, ViewGroup.LayoutParams.WRAP_CONTENT);
        subtitleParams.topMargin = dp(8);
        heroContent.addView(subtitle, subtitleParams);
        hero.addView(heroContent);
        content.addView(hero, new LinearLayout.LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.WRAP_CONTENT));

        MaterialCardView statusCard = new MaterialCardView(this);
        statusCard.setRadius(dp(20));
        statusCard.setCardElevation(0);
        statusCard.setStrokeWidth(dp(1));
        statusCard.setStrokeColor(MaterialColors.getColor(this,
                com.google.android.material.R.attr.colorOutlineVariant, 0));
        LinearLayout status = new LinearLayout(this);
        status.setOrientation(LinearLayout.VERTICAL);
        status.setPadding(dp(20), dp(18), dp(20), dp(18));
        TextView statusTitle = text("Ready to use", 18, onSurface);
        statusTitle.setTypeface(statusTitle.getTypeface(), android.graphics.Typeface.BOLD);
        status.addView(statusTitle);
        TextView statusBody = text(
                "LynxRender is installed. Open your FCL-compatible launcher and choose "
                        + "LynxRender from its renderer settings.", 14, onSurface);
        statusBody.setLineSpacing(dp(4), 1f);
        LinearLayout.LayoutParams bodyParams = new LinearLayout.LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.WRAP_CONTENT);
        bodyParams.topMargin = dp(8);
        status.addView(statusBody, bodyParams);
        statusCard.addView(status);
        LinearLayout.LayoutParams cardParams = new LinearLayout.LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.WRAP_CONTENT);
        cardParams.topMargin = dp(16);
        content.addView(statusCard, cardParams);

        MaterialButton infoButton = new MaterialButton(this);
        infoButton.setText("FCL renderer plugin");
        infoButton.setIconResource(R.drawable.ic_lynxrender);
        infoButton.setIconTint(android.content.res.ColorStateList.valueOf(secondary));
        infoButton.setEnabled(false);
        LinearLayout.LayoutParams buttonParams = new LinearLayout.LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.WRAP_CONTENT);
        buttonParams.topMargin = dp(16);
        content.addView(infoButton, buttonParams);

        setContentView(page);
    }
}
