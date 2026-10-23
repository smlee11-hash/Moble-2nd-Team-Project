const assert=require('node:assert/strict');
const {test}=require('node:test');
const {create,evaluate,list}=require('../app/static/alert_simulation.js');
const now=new Date('2026-10-23T08:00:00Z');

test('200 independent virtual products reach the sample minimum for all three types',()=>{
  const data=create('inspection',now);
  assert.equal(data.records.length,200);
  assert.equal(data.data_source,'UI_SIMULATION');assert.equal(data.persisted,false);
  assert.ok(data.records.every(r=>r.source==='UI_SIMULATION'));
  assert.deepEqual(data.summary.map(r=>[r.valid_count,r.defect_count,r.defect_rate_percent]),[[100,8,8],[100,12,12],[100,10,10]]);
  assert.equal(data.items.length,3);
  assert.ok(data.items.every(r=>r.severity==='INSPECTION_REQUEST' && r.status==='OPEN' && r.title.startsWith('[가상]')));
});
test('normal, warning and insufficient scenarios do not fabricate inspection requests',()=>{
  assert.equal(create('normal',now).items.length,0);
  assert.ok(create('warning',now).items.every(r=>r.severity==='WARNING'));
  const small=create('collecting',now);
  assert.equal(small.records.length,40);assert.equal(small.items.length,0);
  assert.ok(small.summary.every(r=>r.valid_count===20 && r.defect_rate_percent===null && r.severity===null));
  const expired=create('expired',now);
  assert.equal(expired.records.length,200);assert.equal(expired.items.length,0);
  assert.ok(expired.summary.every(r=>r.valid_count===0 && r.defect_rate_percent===null));
});
test('minimum 100, 3/5 percent boundaries, half-open window and HOLD/PENDING exclusions',()=>{
  const row=(t,codes=[],state='PASS')=>({component_type:'MCP3008',created_at:t,final_judgment:state,defect_codes:codes});
  const at='2026-10-23T07:00:00Z',code='MCP_PIN_MISSING';
  const records=Array.from({length:100},(_,i)=>row(at,i<3?[code]:[]));
  const inspect=()=>evaluate(records,now)[1];
  assert.equal(inspect().severity,'WARNING');
  records[3].defect_codes=[code];records[4].defect_codes=[code];
  assert.equal(inspect().severity,'INSPECTION_REQUEST');
  records.push(row(now.toISOString(),[code]),row('2026-10-23T06:59:59Z',[code]),row(at,[code],'HOLD'),row(at,[code],'PENDING'));
  assert.equal(inspect().valid_count,100);assert.equal(inspect().defect_count,5);
  records.shift();assert.equal(inspect().severity,null);
});
test('filters/limits preserve simulated source; discarded data is not reused by a new scenario',()=>{
  const data=create('inspection',now);
  assert.equal(list(data,'active',2).items.length,2);
  assert.equal(list(data,'ACKNOWLEDGED',5).items.length,0);
  assert.equal(list(data,'RESOLVED',5).items.length,0);
  assert.equal(list(data,'all',100).data_source,'UI_SIMULATION');
  assert.throws(()=>list(data,'bad',5));assert.throws(()=>list(data,'active',101));
  const fresh=create('normal',now);assert.equal(fresh.items.length,0);
  assert.notEqual(fresh.records,data.records);assert.equal(data.items.length,3);
});
