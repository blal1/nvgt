package com.samtupy.nvgt;

import android.app.Activity;
import android.app.AlertDialog;
import android.content.DialogInterface;
import android.graphics.Typeface;
import android.view.KeyEvent;
import android.view.View;
import android.view.WindowManager;
import android.view.inputmethod.EditorInfo;
import android.widget.EditText;
import android.widget.LinearLayout;
import android.widget.ScrollView;
import android.widget.TextView;
import java.util.ArrayList;
import java.util.HashMap;
import java.util.Map;
import java.util.Objects;
import java.util.concurrent.CompletableFuture;
import java.io.StringWriter;
import java.io.PrintWriter;
import android.os.PowerManager;
import android.content.Context;
import org.libsdl.app.SDLActivity;

public final class DialogUtils {
	public static String getExceptionInfo(Throwable t) {
		if (t == null) return "Unknown Error";
		StringWriter sw = new StringWriter();
		PrintWriter pw = new PrintWriter(sw);
		t.printStackTrace(pw);
		return sw.toString();
	}

	// android.R.string.yes and no are not used because their texts are OK and Cancel.
	public static String getButtonName(Activity activity, String name) {
		if (name.equals("OK")) return activity.getString(android.R.string.ok);
		if (name.equals("Cancel")) return activity.getString(android.R.string.cancel);
		return "";
	}

	private interface DialogCreator {
		AlertDialog create(CompletableFuture<String> result);
	}
	private static final Map<AlertDialog, CompletableFuture<String>> openDialogs = new HashMap<>(); // Only used by the UI thread.

	// Shows a dialog and blocks the calling thread, which is that of the game, until it is closed. The result is null if the dialog went away without giving one.
	private static String showAndWait(Activity activity, DialogCreator creator) throws Exception {
		Objects.requireNonNull(activity, "activity");
		final CompletableFuture<String> result = new CompletableFuture<>();
		activity.runOnUiThread(() -> {
			try {
				if (activity.isFinishing() || activity.isDestroyed()) throw new IllegalStateException("the activity is closing");
				final AlertDialog dialog = creator.create(result);
				dialog.setCanceledOnTouchOutside(false); // A stray finger must not lose what was typed. The back button still works.
				dialog.setOnDismissListener(d -> {
					openDialogs.remove(dialog);
					result.complete(null);
				});
				dialog.show();
				openDialogs.put(dialog, result);
			} catch (Exception e) {
				result.completeExceptionally(e);
			}
		});
		return result.get();
	}

	// To be called when the activity is destroyed. The system then removes its dialogs without telling them, and the game would wait forever.
	public static void closeAll() {
		for (Map.Entry<AlertDialog, CompletableFuture<String>> entry : new ArrayList<>(openDialogs.entrySet())) {
			entry.getValue().complete(null);
			entry.getKey().dismiss();
		}
		openDialogs.clear();
	}

	// Returns null if the user cancels.
	public static String inputBox(Activity activity, String caption, String prompt, String defaultText, String okButton, String cancelButton) throws Exception {
		return showAndWait(activity, result -> {
			final EditText edit = new EditText(activity);
			edit.setId(View.generateViewId());
			edit.setSingleLine(true);
			edit.setImeOptions(EditorInfo.IME_ACTION_DONE);
			edit.setText(defaultText);
			edit.setSelection(edit.length());
			final AlertDialog dialog = new AlertDialog.Builder(activity)
				.setTitle(caption)
				.setMessage(prompt.isEmpty() ? null : prompt)
				.setView(edit)
				.setPositiveButton(okButton, (dlg, which) -> result.complete(edit.getText().toString()))
				.setNegativeButton(cancelButton, null)
				.create();
			// The key that finishes typing presses OK, as on a computer.
			edit.setOnEditorActionListener((view, action, event) -> {
				if (action != EditorInfo.IME_ACTION_DONE && (event == null || event.getAction() != KeyEvent.ACTION_DOWN)) return false;
				dialog.getButton(DialogInterface.BUTTON_POSITIVE).performClick();
				return true;
			});
			dialog.getWindow().setSoftInputMode(WindowManager.LayoutParams.SOFT_INPUT_STATE_VISIBLE | WindowManager.LayoutParams.SOFT_INPUT_ADJUST_RESIZE);
			dialog.create(); // The view of the message only exists from here on.
			// Without this, a screen reader only says that there is a text field.
			TextView message = dialog.findViewById(android.R.id.message);
			if (message != null && !prompt.isEmpty()) message.setLabelFor(edit.getId());
			else edit.setHint(caption);
			edit.requestFocus();
			return dialog;
		});
	}

	// Shows a text that can be scrolled, selected and copied. Returns an empty string.
	public static String infoBox(Activity activity, String caption, String prompt, String text, String closeButton) throws Exception {
		showAndWait(activity, result -> {
			// Everything scrolls together, so that a long prompt can't push the text away.
			LinearLayout container = new LinearLayout(activity);
			container.setOrientation(LinearLayout.VERTICAL);
			int padding = (int)(16 * activity.getResources().getDisplayMetrics().density);
			container.setPadding(padding, padding, padding, padding);
			if (!prompt.isEmpty()) {
				TextView label = new TextView(activity);
				label.setText(prompt);
				label.setTypeface(Typeface.DEFAULT_BOLD);
				container.addView(label);
			}
			TextView content = new TextView(activity);
			content.setText(text);
			content.setTextIsSelectable(true);
			container.addView(content);
			ScrollView scroller = new ScrollView(activity);
			scroller.addView(container);
			return new AlertDialog.Builder(activity)
				.setTitle(caption)
				.setView(scroller)
				.setPositiveButton(closeButton, null)
				.create();
		});
		return "";
	}

	public static boolean isWindowActive(Activity activity) {
		if (activity == null) return false;
		PowerManager pm = (PowerManager)activity.getSystemService(Context.POWER_SERVICE);
		boolean screenOn = pm == null || pm.isInteractive();
		return activity.hasWindowFocus() && SDLActivity.mIsResumedCalled && screenOn;
	}
}
