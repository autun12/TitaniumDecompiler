class OpaqueUnreachableDemo {

  public static void runAnalysis() {
    int x = 5;

    // Basic Block 1: Entry
    System.out.println("Starting analysis...");

    // Math identity: x^2 is always >= 0 for real numbers.
    // Therefore, (x * x < 0) is an opaque predicate evaluating to false.
    if (x * x < 0) {
      // Basic Block 2: UNREACHABLE BASIC BLOCK
      System.out.println("Dead code / Unreachable basic block.");
      System.out.println("CFG tools will generate a node for this that has no valid in-edges.");
    }

    // Basic Block 3: Exit
    System.out.println("Analysis completed.");
  }

  public static void main(String[] args) {
    runAnalysis();
  }
}
