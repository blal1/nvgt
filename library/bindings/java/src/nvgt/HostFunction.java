package nvgt;

/** A function that scripts can call, see {@link Engine#register}. */
@FunctionalInterface
public interface HostFunction {
	/**
	 * Receives the arguments and returns the result, or null if the function is declared to return nothing. New values of &amp;out and &amp;inout parameters are stored in the array.
	 * An exception is thrown in the script. This runs on the thread of the script that calls it.
	 * Objects among the arguments are closed when it returns, use {@link NvgtObject#duplicate} to keep one. An object that it returns still belongs to the program.
	 */
	Object call(Object[] arguments) throws Exception;
}
