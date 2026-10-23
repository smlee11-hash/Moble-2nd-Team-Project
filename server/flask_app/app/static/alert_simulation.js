/* Browser-memory examples only. No API, DB, storage, timer or equipment calls. */
(function (root) {
  'use strict';
  const policy = Object.freeze({minutes:60, minimum:100, warning:3, inspection:5});
  const kinds = [
    ['MCP3008','MCP_LABEL_MISSING','MCP3008 라벨 누락'],
    ['MCP3008','MCP_PIN_MISSING','MCP3008 핀 누락'],
    ['CAMERA_MODULE','CAM_LENS_MISSING','카메라 모듈 렌즈 누락']
  ];
  const scenarios = {
    inspection:{count:100, defects:[8,12,10]},
    warning:{count:100, defects:[4,3,4]},
    normal:{count:100, defects:[1,2,0]},
    collecting:{count:20, defects:[8,12,10]},
    expired:{count:100, defects:[8,12,10], expired:true}
  };
  function evaluate(records, now) {
    const end = new Date(now).getTime(), start = end-policy.minutes*60000;
    if (!Number.isFinite(end)) throw new Error('Invalid simulation time');
    return kinds.map(([component,type,label])=>{
      const valid = records.filter(r=>r.component_type===component && ['PASS','DEFECT'].includes(r.final_judgment) &&
        Date.parse(r.created_at)>=start && Date.parse(r.created_at)<end);
      const defect = valid.filter(r=>r.defect_codes.includes(type)).length;
      const ready = valid.length>=policy.minimum;
      const rate = ready ? defect/valid.length*100 : null;
      const severity = !ready ? null : rate>=policy.inspection ? 'INSPECTION_REQUEST' : rate>=policy.warning ? 'WARNING' : 'NORMAL';
      return {component_type:component,defect_type:type,label,valid_count:valid.length,defect_count:defect,
        minimum_count:policy.minimum,defect_rate_percent:rate,sample_status:ready?'READY':'COLLECTING',severity,
        window:{start:new Date(start).toISOString(),end:new Date(end).toISOString(),minutes:policy.minutes}};
    });
  }
  function create(scenario='inspection', now=new Date()) {
    const setup=scenarios[scenario];
    if (!setup) throw new Error('Unknown simulation scenario');
    const end=new Date(now).getTime(), records=[];
    for (const component of ['MCP3008','CAMERA_MODULE']) {
      for (let i=0;i<setup.count;i++) {
        const codes=kinds.flatMap(([kind,type],j)=>kind===component && i<setup.defects[j] ? [type] : []);
        records.push({source:'UI_SIMULATION',component_type:component,
          created_at:new Date(end-(setup.expired?61:1)*60000-i*1000).toISOString(),
          final_judgment:codes.length?'DEFECT':'PASS',defect_codes:codes});
      }
    }
    const summary=evaluate(records,now);
    const items=summary.filter(r=>r.severity && r.severity!=='NORMAL').map((r,i)=>({
      ...r,alert_id:'SIM-'+(i+1),data_source:'UI_SIMULATION',policy_status:'TEMPORARY',status:'OPEN',
      threshold_percent:r.severity==='WARNING'?policy.warning:policy.inspection,
      title:'[가상] '+r.label+' '+(r.severity==='WARNING'?'주의':'점검 요청'),
      message:'가상 검사 '+r.valid_count+'개 중 '+r.defect_count+'개 불량으로 시험 기준에 도달했습니다.',
      check_guide:'화면 동작 확인용 예시입니다. 실제 공정 점검 요청이나 설비 명령이 아닙니다.',
      occurred_at:new Date(end).toISOString(),acknowledged_at:null,resolved_at:null,process_name:null
    }));
    return {data_source:'UI_SIMULATION',persisted:false,scenario,generated_at:new Date(end).toISOString(),records,summary,items};
  }
  function list(data,status,limit) {
    if (!['active','all','OPEN','ACKNOWLEDGED','RESOLVED'].includes(status) || !Number.isInteger(limit) || limit<1 || limit>100) throw new Error('Invalid simulation filter');
    return {...data,items:data.items.filter(r=>status==='all' || status==='active' && r.status!=='RESOLVED' || r.status===status).slice(0,limit),
      filter:{status,limit},total_count_available:false};
  }
  const simulation={create,evaluate,list,policy};
  if (typeof module==='object' && module.exports) module.exports=simulation;
  else root.AlertSimulation=simulation;
})(typeof globalThis==='object'?globalThis:this);
