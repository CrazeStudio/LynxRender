package git.artdeell.gl4eswrapper;

import android.app.Activity;
import android.os.Bundle;
import android.widget.TextView;

/**
 * The APK is an FCL renderer plugin. Launchers load libltw.so directly; this
 * activity is only present to make the plugin discoverable and explain its use
 * when opened manually.
 */
public class MainActivity extends Activity {
    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);

        TextView message = new TextView(this);
        message.setText("LynxRender is installed as a renderer plugin.\n\n"
                + "Select LynxRender in your FCL-compatible launcher's renderer settings.");
        message.setTextSize(18);
        message.setPadding(32, 32, 32, 32);
        setContentView(message);
    }
}
