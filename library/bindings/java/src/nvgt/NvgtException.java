package nvgt;

/** An error of the library or of a script. */
public final class NvgtException extends RuntimeException {
	private static final long serialVersionUID = 1;
	final int number;
	private final int exitCode;

	/** A function that scripts call can throw this to choose the code that get_last_error() returns in the script. */
	public NvgtException(ErrorCode code, String message) {
		this(code.number, message, 0);
	}
	NvgtException(int number, String message, int exitCode) {
		super(message);
		this.number = number;
		this.exitCode = exitCode;
	}
	public ErrorCode code() { return ErrorCode.of(number); }
	/** What the script gave to exit(). Only means something if the code is {@link ErrorCode#EXITED}. */
	public int exitCode() { return exitCode; }
}
