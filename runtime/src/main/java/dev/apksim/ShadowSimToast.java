package dev.apksim;

import android.app.Application;
import android.graphics.PixelFormat;
import android.os.Handler;
import android.os.Looper;
import android.view.Gravity;
import android.view.View;
import android.view.WindowManager;
import android.view.WindowManager.LayoutParams;
import android.view.accessibility.AccessibilityEvent;
import android.widget.Toast;
import android.widget.ToastPresenter;
import org.robolectric.RuntimeEnvironment;
import org.robolectric.annotation.Implementation;
import org.robolectric.annotation.Implements;
import org.robolectric.shadows.ShadowToast;

/**
 * A shown toast also reaches what listens for accessibility events, as a device's does: the system announces it as a
 * TYPE_NOTIFICATION_STATE_CHANGED event of class {@code android.widget.Toast} with the toast's text. UiAutomator
 * listeners (Maestro's driver finds a toast that way, since a toast has no window of the app's) and the screen reader
 * see it; Robolectric's {@code show} only records it.
 */
@Implements(android.widget.Toast.class)
public class ShadowSimToast extends ShadowToast {
  @org.robolectric.annotation.RealObject private android.widget.Toast real;

  // Only the main looper changes the visible window, even when show/cancel come from another thread.
  private static ShadowSimToast visible;
  private final Handler main = new Handler(Looper.getMainLooper());
  private final Runnable dismiss = this::hide;
  private View window;

  @Implementation
  @Override
  protected void cancel() {
    super.cancel();
    main.post(dismiss);
  }

  private void hide() {
    if (visible != this) return;
    visible = null;
    main.removeCallbacks(dismiss);
    if (window.getParent() != null) {
      window.getContext().getSystemService(WindowManager.class).removeViewImmediate(window);
    }
    window = null;
  }

  @SuppressWarnings("deprecation")
  private void display(Application app, View custom, CharSequence text) {
    if (visible != null) visible.hide();
    View view = custom != null ? custom : ToastPresenter.getTextToastView(app, text);
    if (view.getParent() != null) return;
    LayoutParams lp = new LayoutParams(LayoutParams.WRAP_CONTENT, LayoutParams.WRAP_CONTENT, LayoutParams.TYPE_TOAST,
        LayoutParams.FLAG_NOT_FOCUSABLE | LayoutParams.FLAG_NOT_TOUCHABLE,
        PixelFormat.TRANSLUCENT);
    lp.setTitle("Toast");
    lp.gravity = getGravity() == 0 ? Gravity.BOTTOM | Gravity.CENTER_HORIZONTAL : getGravity();
    lp.x = getXOffset();
    lp.y = getGravity() == 0 ? Math.round(80 * app.getResources().getDisplayMetrics().density) : getYOffset();
    view.getContext().getSystemService(WindowManager.class).addView(view, lp);
    window = view;
    visible = this;
    main.postDelayed(dismiss, getDuration() == Toast.LENGTH_LONG ? 3500 : 2000);
  }

  @Implementation
  @Override
  protected void show() {
    super.show();
    try {
      Application app = RuntimeEnvironment.getApplication();
      if (app == null) return;
      View view = real.getView();
      CharSequence text = view == null ? ShadowToast.getTextOfLatestToast() : null;
      if (view != null || text != null) main.post(() -> display(app, view, text));
      AccessibilityEvent event = new AccessibilityEvent();
      event.setEventType(AccessibilityEvent.TYPE_NOTIFICATION_STATE_CHANGED);
      event.setClassName(android.widget.Toast.class.getName());
      event.setPackageName(app.getPackageName());
      event.setEventTime(android.os.SystemClock.uptimeMillis());
      if (view != null) {
        // A toast with its own view (setView) has no text of its own: the view says what it shows, as the system asks it.
        view.dispatchPopulateAccessibilityEvent(event);
      } else {
        if (text != null) event.getText().add(text);
      }
      if (event.getText().isEmpty()) return;
      if (Uia.connected()) Uia.onEvent(event);
      else Uia.announce(event);
      ScreenReader.onEvent(event);
    } catch (RuntimeException e) {
      // The toast was shown; only its announcement failed.
    }
  }
}
