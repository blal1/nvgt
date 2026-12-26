package nvgt;

/** The reason of an error. Those below 1000 are the same as the ones that get_last_error() returns in scripts. */
public enum ErrorCode {
	CANCELED(-12), UNKNOWN(1), INVALID_ARGUMENT(2), INVALID_STATE(3), NOT_SUPPORTED(4), OUT_OF_MEMORY(5), NOT_FOUND(6), ALREADY_EXISTS(7), ACCESS_DENIED(8), IN_USE(9), NOT_EMPTY(10), INVALID_PATH(11), DISK_FULL(12), READ(13), WRITE(14), INVALID_DATA(15), DECRYPTION(16), TIMEOUT(17), HOST_NOT_FOUND(18), CONNECTION_FAILED(19), CONNECTION_LOST(20), TLS(21), NETWORK(22), AUDIO_DEVICE(23),
	/** A script, an object or the engine was already released. */
	INVALID_HANDLE(1000),
	/** The message holds the messages of the compiler. */
	COMPILATION(1001),
	/** A script threw an exception that it didn't catch. The message tells where. */
	EXCEPTION(1002),
	/** The script called exit(), see {@link NvgtException#exitCode()}. */
	EXITED(1003);

	final int number;
	ErrorCode(int number) { this.number = number; }

	static ErrorCode of(int number) {
		for (ErrorCode code : values()) if (code.number == number) return code;
		return UNKNOWN;
	}
}
