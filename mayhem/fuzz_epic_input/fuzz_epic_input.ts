// Fuzzes the coercion of client-supplied tool arguments for wrapped Epic tools (src/surface/epic-input.ts):
// JSON-in-a-string expansion and asset-ref path expansion, through the exported entry points.
import { McpError } from "../../src/core/errors.js";
import { expandRefPath, resolveEpicToolInput, type EpicInputSchema } from "../../src/surface/epic-input.js";

// A schema with the property kinds the resolver treats specially: asset refs (required and optional),
// a widget ref, a list of refs, an enum, nested objects and arrays, scalars.
const REF = { type: "object", properties: { refPath: { type: "string" } } };
const SCHEMA: EpicInputSchema = {
  properties: {
    blueprint: REF,
    startWidget: REF,
    refs: { type: "array", items: REF },
    mode: { type: "string", enum: ["Add", "Remove"] },
    count: { type: "integer" },
    options: { type: "object", properties: { name: { type: "string" }, tags: { type: "array", items: { type: "string" } } } },
  },
  required: ["blueprint"],
};
const OPTIONAL_REFS: EpicInputSchema = { properties: { target: REF, extra: REF } };

export function fuzz(data: Buffer): void {
  const text = data.toString("utf8");
  const expanded = expandRefPath(text);
  if (typeof expanded !== "string") throw new Error("expandRefPath did not return a string");

  // The text as each shape of client value: a flat string, a JSON string, a decoded JSON object.
  let json: unknown;
  try {
    json = JSON.parse(text);
  } catch (e) {
    if (!(e instanceof SyntaxError)) throw e;
  }
  const bags: Record<string, unknown>[] = [
    { input: text },
    { blueprint: text, assetPath: text, mode: text, options: text, refs: text },
    { assetPath: text, startWidget: text, path: text },
    { input: json, blueprint: json, assetPath: json },
    { inputJson: text },
  ];
  if (json && typeof json === "object" && !Array.isArray(json)) bags.push(json as Record<string, unknown>);

  for (const params of bags) {
    for (const schema of [SCHEMA, OPTIONAL_REFS, undefined]) {
      // The documented rejection is McpError (INVALID_PARAMS); anything else thrown is a bug.
      try {
        resolveEpicToolInput("Fuzz.Toolset.Tool", schema, params);
      } catch (e) {
        if (!(e instanceof McpError)) throw e;
      }
    }
  }
}
