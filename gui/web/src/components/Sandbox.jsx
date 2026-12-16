import { useState } from 'react';
import { evaluate } from '../lib/api.js';

const DEFAULT_ROWS = [
  { patient_id: 'P001', value: '180', timestamp: '2026-10-31T08:00:00Z' },
  { patient_id: 'P002', value: '275', timestamp: '2026-10-31T09:00:00Z' },
  { patient_id: 'P003', value: '310', timestamp: '2026-10-31T10:00:00Z' },
];

const DEFAULT_EVAL_TIME = '2026-10-31T12:00:00Z';

function buildDataset(tableName, evalTime, rows) {
  return {
    schemaVersion: 1,
    evaluationTime: evalTime,
    Bindings: { 'Labs.glucose': { table: tableName, column: 'value' } },
    tables: [
      {
        name: tableName,
        patientIdColumn: 'patient_id',
        timestampColumn: 'timestamp',
        defaultValueColumn: 'value',
        columns: [
          { name: 'patient_id', type: 'String' },
          { name: 'timestamp', type: 'DateTime' },
          { name: 'value', type: 'Float' },
        ],
        rows: rows.map((r) => ({
          patient_id: r.patient_id.trim(),
          timestamp: r.timestamp.trim(),
          value: r.value === '' ? null : Number(r.value),
        })),
      },
    ],
  };
}

/*
 * Clinical Data Evaluator: runs the compiled C11 evaluator (/api/evaluate)
 * against editable patient observation rows or raw Dataset JSON.
 */
export default function Sandbox({ code, onClose, onLog }) {
  const [tableName, setTableName] = useState('glucose_data');
  const [evalTime, setEvalTime] = useState(DEFAULT_EVAL_TIME);
  const [rows, setRows] = useState(DEFAULT_ROWS);
  const [rawMode, setRawMode] = useState(false);
  const [rawJson, setRawJson] = useState(() =>
    JSON.stringify(buildDataset('glucose_data', DEFAULT_EVAL_TIME, DEFAULT_ROWS), null, 2)
  );
  const [result, setResult] = useState(null);
  const [error, setError] = useState(null);
  const [running, setRunning] = useState(false);

  function updateRow(idx, field, val) {
    setRows((rs) => rs.map((r, i) => (i === idx ? { ...r, [field]: val } : r)));
  }

  function addRow() {
    const next = `P00${rows.length + 1}`;
    setRows((rs) => [...rs, { patient_id: next, value: '220', timestamp: '2026-10-31T11:00:00Z' }]);
  }

  function removeRow(idx) {
    setRows((rs) => rs.filter((_, i) => i !== idx));
  }

  function toggleRaw() {
    if (!rawMode) {
      setRawJson(JSON.stringify(buildDataset(tableName, evalTime, rows), null, 2));
    }
    setRawMode((m) => !m);
  }

  function reset() {
    setTableName('glucose_data');
    setEvalTime(DEFAULT_EVAL_TIME);
    setRows(DEFAULT_ROWS);
    setRawJson(JSON.stringify(buildDataset('glucose_data', DEFAULT_EVAL_TIME, DEFAULT_ROWS), null, 2));
    setResult(null);
    setError(null);
  }

  async function runEvaluate() {
    setRunning(true);
    setError(null);
    try {
      const payload = rawMode ? rawJson : buildDataset(tableName, evalTime, rows);
      const res = await evaluate(code, payload);
      setResult(res);
      const fired = (res.results || []).reduce((n, r) => n + (r.actions?.length || 0), 0);
      onLog?.([
        {
          level: res.success ? 'ok' : 'err',
          text: `C11 evaluate: ${res.results?.length || 0} patient(s), ${fired} action(s), ${res.diagnostics?.length || 0} diagnostic(s)`,
        },
      ]);
    } catch (err) {
      setError(err.message);
      onLog?.([{ level: 'err', text: `C11 evaluate failed: ${err.message}` }]);
    } finally {
      setRunning(false);
    }
  }

  return (
    <aside className="flex h-full w-[360px] shrink-0 flex-col overflow-hidden border-l border-cyan-400/15 bg-helix-surface">
      <div className="flex shrink-0 items-center gap-1 border-b border-cyan-400/15 px-2.5 py-2">
        <span className="flex-1 text-[10.5px] font-bold uppercase tracking-[1.5px] text-helix-muted">
          C11 Clinical Evaluator
        </span>
        <button className="btn px-2 py-0.5 text-[10px]" onClick={toggleRaw}>
          {rawMode ? 'Table' : 'JSON'}
        </button>
        <button className="btn btn-icon" onClick={onClose} title="Close evaluator" aria-label="Close evaluator">
          <svg viewBox="0 0 24 24" fill="none" stroke="currentColor" strokeWidth="2" strokeLinecap="round" strokeLinejoin="round"><line x1="18" y1="6" x2="6" y2="18" /><line x1="6" y1="6" x2="18" y2="18" /></svg>
        </button>
      </div>

      {/* dataset editor */}
      {!rawMode ? (
        <div className="shrink-0 border-b border-cyan-400/15 p-3">
          <div className="mb-2 grid grid-cols-2 gap-1.5">
            <label className="flex flex-col gap-0.5">
              <span className="font-mono text-[10px] text-helix-dim">Table / Series</span>
              <input className="field text-[11px] text-tok-clinical" value={tableName} onChange={(e) => setTableName(e.target.value)} />
            </label>
            <label className="flex flex-col gap-0.5">
              <span className="font-mono text-[10px] text-helix-dim">Evaluation Time</span>
              <input className="field text-[11px] text-helix-text" value={evalTime} onChange={(e) => setEvalTime(e.target.value)} />
            </label>
          </div>

          <div className="mb-1.5 flex items-center justify-between">
            <span className="text-[10px] font-bold uppercase tracking-wider text-helix-muted">Patient Observations</span>
            <button className="btn px-2 py-0.5 text-[10px]" onClick={addRow}>+ Row</button>
          </div>

          <div className="max-h-40 space-y-1 overflow-y-auto pr-0.5">
            {rows.map((r, i) => (
              <div key={i} className="grid grid-cols-[62px_68px_1fr_20px] items-center gap-1">
                <input
                  className="field px-1.5 py-1 font-mono text-[10.5px]"
                  value={r.patient_id}
                  onChange={(e) => updateRow(i, 'patient_id', e.target.value)}
                  aria-label="Patient ID"
                />
                <input
                  className="field px-1.5 py-1 font-mono text-[10.5px] text-tok-clinical"
                  value={r.value}
                  inputMode="decimal"
                  onChange={(e) => updateRow(i, 'value', e.target.value)}
                  aria-label="Value"
                />
                <input
                  className="field px-1.5 py-1 font-mono text-[10px] text-helix-muted"
                  value={r.timestamp}
                  onChange={(e) => updateRow(i, 'timestamp', e.target.value)}
                  aria-label="Timestamp"
                />
                <button
                  className="text-center font-mono text-xs text-helix-dim hover:text-helix-err"
                  onClick={() => removeRow(i)}
                  title="Remove row"
                  aria-label="Remove row"
                >
                  ×
                </button>
              </div>
            ))}
          </div>
        </div>
      ) : (
        <div className="shrink-0 p-3 pb-0">
          <textarea
            className="h-48 w-full resize-y rounded-md border border-cyan-400/15 bg-helix-deep p-2 font-mono text-[10.5px] leading-normal text-tok-ident outline-none focus:border-helix-cyan"
            value={rawJson}
            onChange={(e) => setRawJson(e.target.value)}
            spellCheck={false}
            aria-label="Dataset JSON"
          />
        </div>
      )}

      {/* actions */}
      <div className="flex shrink-0 gap-2 p-3">
        <button className="btn btn-primary flex-1 justify-center" onClick={runEvaluate} disabled={running}>
          <svg viewBox="0 0 24 24" fill="none" stroke="currentColor" strokeWidth="2" strokeLinecap="round" strokeLinejoin="round"><polygon points="5 3 19 12 5 21 5 3" /></svg>
          {running ? 'Evaluating…' : 'Evaluate (C11)'}
        </button>
        <button className="btn" onClick={reset} title="Reset dataset">Reset</button>
      </div>

      {/* evaluation output */}
      <div className="min-h-0 flex-1 overflow-y-auto px-3 pb-3 font-mono text-[11px] leading-relaxed">
        {error && <div className="rounded border border-rose-500/40 bg-rose-500/10 p-2 text-helix-err">{error}</div>}
        {!result && !error && (
          <div className="text-helix-dim">
            Edit patient values and click “Evaluate (C11)” to run the compiled C11 engine against this dataset.
          </div>
        )}
        {result && (
          <div className="space-y-2">
            {(result.diagnostics || []).map((d, i) => (
              <div key={`d-${i}`} className="rounded border-l-2 border-l-helix-warn bg-helix-deep px-2 py-1 text-[10.5px] text-helix-warn">
                [{d.severity || 'info'}] {d.message}
              </div>
            ))}
            {(result.results || []).map((r, i) => {
              const actions = r.actions || [];
              const fired = actions.some((a) => a.kind === 'alert');
              return (
                <div key={i} className="rounded-md border border-white/10 bg-helix-deep p-2">
                  <div className="flex items-center justify-between gap-2">
                    <span className="font-bold text-helix-text">{r.patientId}</span>
                    <span className={`rounded px-1.5 py-0.5 text-[9.5px] font-bold uppercase ${
                      fired ? 'bg-rose-500/20 text-helix-err' : 'bg-emerald-400/15 text-helix-ok'
                    }`}>
                      {fired ? 'Alert Fired' : actions.length ? actions[0].kind : 'No Alert'}
                    </span>
                  </div>
                  <div className="mt-0.5 text-[10px] text-helix-dim">rule: {r.ruleName}</div>
                  {actions.map((a, j) => (
                    <div key={j} className={`mt-1 text-[10.5px] ${a.kind === 'alert' ? 'text-helix-err' : 'text-helix-warn'}`}>
                      → {a.kind.toUpperCase()}: {a.message || a.target || JSON.stringify(a)}
                      {a.level ? ` [${a.level}]` : ''}
                    </div>
                  ))}
                </div>
              );
            })}
          </div>
        )}
      </div>
    </aside>
  );
}
