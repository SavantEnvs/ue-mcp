// Fuzzes the config-hierarchy line parser and op applier (src/codeintel/config-hierarchy.ts).
import { applyOp, displayValue, parseConfigLines } from "../../src/codeintel/config-hierarchy.js";

export function fuzz(data: Buffer): void {
  const lines = parseConfigLines(data.toString("utf8"));
  // Apply the lines to one key, the way a layer stack does.
  let values: string[] = [];
  for (const line of lines) values = applyOp(values, line);
  displayValue(values);
}
