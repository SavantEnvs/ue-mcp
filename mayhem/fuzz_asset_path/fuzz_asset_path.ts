// Fuzzes the asset-path boundary every tool call passes through (src/surface/asset-path.ts).
import { McpError } from "../../src/core/errors.js";
import { coerceAssetPathValue, normalizeUnrealAssetPath, splitAssetPath } from "../../src/surface/asset-path.js";

export function fuzz(data: Buffer): void {
  const text = data.toString("utf8");
  // The documented contract is to throw McpError for a path it cannot repair; anything else is a bug.
  try {
    const normalized = normalizeUnrealAssetPath(text);
    if (!normalized.startsWith("/") || normalized.includes("\\") || normalized.includes("//")) {
      throw new Error(`normalizeUnrealAssetPath returned a non-canonical path: ${JSON.stringify(normalized)}`);
    }
    const { packagePath, name } = splitAssetPath(normalized);
    if (`${packagePath}/${name}` !== normalized) throw new Error("splitAssetPath does not round-trip");
  } catch (e) {
    if (!(e instanceof McpError)) throw e;
  }
  // Same bytes as a client-flattened value, and as a JSON object reference.
  coerceAssetPathValue(text);
  try {
    coerceAssetPathValue(JSON.parse(text));
  } catch (e) {
    if (!(e instanceof SyntaxError)) throw e;
  }
}
