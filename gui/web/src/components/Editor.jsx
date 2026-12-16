import { useEffect, useMemo, useRef } from 'react';
import MonacoEditor, { loader } from '@monaco-editor/react';
import * as monaco from 'monaco-editor/esm/vs/editor/editor.api';
import 'monaco-editor/esm/vs/editor/edcore.main.js';
import EditorWorker from 'monaco-editor/esm/vs/editor/editor.worker?worker';
import { registerHelixLanguage } from '../editor/language.ts';
import { HelixIntelliSense } from '../editor/intellisense/engine.ts';

self.MonacoEnvironment = {
  getWorker: () => new EditorWorker(),
};
loader.config({ monaco });

const DEFAULT_DATASET = {
  schemaVersion: 1,
  evaluationTime: '2026-10-31T12:00:00Z',
  Bindings: { 'Labs.glucose': { table: 'glucose_data', column: 'value' } },
  tables: [
    {
      name: 'glucose_data',
      patientIdColumn: 'patient_id',
      timestampColumn: 'timestamp',
      defaultValueColumn: 'value',
      columns: [
        { name: 'patient_id', type: 'String' },
        { name: 'timestamp', type: 'DateTime' },
        { name: 'value', type: 'Float' },
      ],
      rows: [
        { patient_id: 'P001', value: 180, timestamp: '2026-10-31T08:00:00Z' },
        { patient_id: 'P002', value: 275, timestamp: '2026-10-31T09:00:00Z' },
        { patient_id: 'P003', value: 310, timestamp: '2026-10-31T10:00:00Z' },
      ],
    },
  ],
};

let themeRegistered = false;
function ensureTheme() {
  if (themeRegistered) return;
  themeRegistered = true;
  monaco.editor.defineTheme('helix-ide-dark', {
    base: 'vs-dark',
    inherit: true,
    rules: [
      { token: 'keyword', foreground: '38bdf8', fontStyle: 'bold' },
      { token: 'type', foreground: '2dd4bf' },
      { token: 'identifier', foreground: 'e2e8f0' },
      { token: 'string', foreground: '34d399' },
      { token: 'number', foreground: 'fbbf24' },
      { token: 'comment', foreground: '64748b', fontStyle: 'italic' },
      { token: 'operator', foreground: 'c084fc' },
      { token: 'delimiter', foreground: '94a3b8' },
    ],
    colors: {
      'editor.background': '#070c17',
      'editor.foreground': '#e2e8f0',
      'editorLineNumber.foreground': '#475569',
      'editorLineNumber.activeForeground': '#00f2fe',
      'editor.lineHighlightBackground': '#0f172a',
      'editorCursor.foreground': '#00f2fe',
      'editor.selectionBackground': '#0ea5e933',
      'editorGutter.background': '#070c17',
      'editorWidget.background': '#0d1526',
      'editorWidget.border': '#22d3ee33',
      'editorSuggestWidget.background': '#0d1526',
      'editorSuggestWidget.border': '#22d3ee33',
      'editorSuggestWidget.selectedBackground': '#0ea5e933',
      'editorHoverWidget.background': '#0d1526',
      'editorHoverWidget.border': '#22d3ee33',
    },
  });
}

/*
 * Monaco-backed HELIX source editor with full predictive IntelliSense
 * (completions, ghost-text predictions, hover docs, quick fixes, go-to-def,
 * document symbols, signature help) and live C11 diagnostic markers.
 */
export default function Editor({
  documentId,
  code,
  onChange,
  diagnostics = [],
  onCursor,
  findOpen,
  onCloseFind,
  editorRef,
  dataset = DEFAULT_DATASET,
}) {
  const monacoEditorRef = useRef(null);
  const intellisenseRef = useRef(null);
  const providerDispRef = useRef(null);
  const cursorDispRef = useRef(null);
  const latestRef = useRef({ code, dataset, documentId });
  latestRef.current = { code, dataset, documentId };

  if (!intellisenseRef.current) {
    intellisenseRef.current = new HelixIntelliSense();
  }

  const options = useMemo(
    () => ({
      ariaLabel: 'HELIX source editor',
      fontSize: 13.5,
      lineHeight: 22,
      fontFamily: '"JetBrains Mono", "Cascadia Code", monospace',
      minimap: { enabled: false },
      padding: { top: 14, bottom: 14 },
      lineNumbersMinChars: 3,
      scrollBeyondLastLine: false,
      automaticLayout: true,
      wordWrap: 'off',
      renderLineHighlight: 'line',
      tabSize: 4,
      overviewRulerBorder: false,
      inlineSuggest: { enabled: true },
      quickSuggestions: { other: 'on', comments: 'off', strings: 'on' },
      suggestOnTriggerCharacters: true,
      parameterHints: { enabled: true },
      lightbulb: { enabled: monaco.editor.ShowLightbulbIconMode.On },
      suggest: { preview: true, showStatusBar: true },
    }),
    [],
  );

  /* ---- imperative API exposed to parent (Diagnostics/Tokens click-to-jump) ---- */
  useEffect(() => {
    if (!editorRef) return;
    editorRef.current = {
      jumpTo(line, col = 1) {
        const ed = monacoEditorRef.current;
        if (!ed) return;
        const pos = { lineNumber: Math.max(1, line), column: Math.max(1, col) };
        ed.revealLineInCenter(pos.lineNumber);
        ed.setPosition(pos);
        ed.focus();
      },
      insert(text) {
        const ed = monacoEditorRef.current;
        if (!ed) return;
        const sel = ed.getSelection();
        if (!sel) return;
        ed.executeEdits('helix-insert', [{ range: sel, text, forceMoveMarkers: true }]);
        ed.focus();
      },
    };
  }, [editorRef]);

  /* ---- trigger Monaco Find when TopBar Find button / Ctrl+F is clicked ---- */
  useEffect(() => {
    if (!findOpen) return;
    monacoEditorRef.current?.getAction('actions.find')?.run();
    onCloseFind?.();
  }, [findOpen, onCloseFind]);

  /* ---- sync C11 + terminology diagnostics to Monaco squiggly markers ---- */
  useEffect(() => {
    const ed = monacoEditorRef.current;
    const model = ed?.getModel();
    if (!model) return;
    const lineCount = model.getLineCount();
    const markers = diagnostics.map((d) => {
      const line = Math.max(1, Math.min(d.line || 1, lineCount));
      const maxCol = model.getLineMaxColumn(line);
      const startCol = Math.max(1, Math.min(d.column || 1, maxCol));
      const endCol = Math.min(maxCol, startCol + 1);
      return {
        severity:
          d.severity === 'warning'
            ? monaco.MarkerSeverity.Warning
            : monaco.MarkerSeverity.Error,
        message: d.message,
        source: d.source || d.severity || 'helix',
        startLineNumber: line,
        startColumn: startCol,
        endLineNumber: line,
        endColumn: endCol,
      };
    });
    monaco.editor.setModelMarkers(model, 'helix', markers);
  }, [diagnostics, code, documentId]);

  /* ---- dispose providers on unmount ---- */
  useEffect(() => {
    return () => {
      providerDispRef.current?.dispose();
      cursorDispRef.current?.dispose();
    };
  }, []);

  function handleMount(editor) {
    ensureTheme();
    monaco.editor.setTheme('helix-ide-dark');
    monacoEditorRef.current = editor;

    providerDispRef.current?.dispose();
    providerDispRef.current = registerHelixLanguage(monaco, {
      intellisense: intellisenseRef.current,
      getDataset: () => latestRef.current.dataset,
      getFilename: () => String(latestRef.current.documentId || 'module.helix'),
      isAutoSuggestEnabled: () => true,
      isInlinePredictionsEnabled: () => true,
    });

    cursorDispRef.current?.dispose();
    cursorDispRef.current = editor.onDidChangeCursorPosition((e) => {
      const model = editor.getModel();
      const offset = model ? model.getOffsetAt(e.position) : 0;
      onCursor?.({
        line: e.position.lineNumber,
        col: e.position.column,
        offset,
      });
    });

    const pos = editor.getPosition();
    if (pos) {
      onCursor?.({ line: pos.lineNumber, col: pos.column, offset: 0 });
    }
  }

  return (
    <div className="relative flex min-h-0 flex-1 overflow-hidden bg-helix-deep">
      <MonacoEditor
        height="100%"
        language="helix"
        theme="helix-ide-dark"
        value={code}
        onChange={(value) => onChange(value ?? '')}
        onMount={handleMount}
        options={options}
        loading={
          <div className="flex h-full w-full items-center justify-center font-mono text-xs text-helix-dim">
            Loading HELIX Monaco Editor…
          </div>
        }
      />
    </div>
  );
}
