"use strict";
(() => {
  const $ = id => document.getElementById(id);
  if(document.body.dataset.history!=='true'||document.body.dataset.mode==='preview')return;
  const fields={from:'history-from',to:'history-to',component:'history-component',judgment:'history-judgment',id:'history-id',source:'history-source'};
  const labels={PASS:'정상',DEFECT:'불량',HOLD:'보류',PENDING:'검사 대기',FAULT:'실행 오류'};
  const defects={MCP_LABEL_MISSING:'라벨 누락',MCP_PIN_MISSING:'핀 누락',CAM_LENS_MISSING:'렌즈 누락'};
  const sources={VISION_PC:'실제 검출 · VISION_PC',SIMULATOR:'시험 기록 · SIMULATOR',all:'전체 · 시험 기록 포함'};
  const formatTime=value=>new Intl.DateTimeFormat('ko-KR',{timeZone:'Asia/Seoul',dateStyle:'short',timeStyle:'medium'}).format(new Date(value));
  const today=()=>new Intl.DateTimeFormat('sv-SE',{timeZone:'Asia/Seoul',year:'numeric',month:'2-digit',day:'2-digit'}).format(new Date());
  const text=(id,value)=>{$(id).textContent=value;};
  const element=(tag,value,cls)=>{const e=document.createElement(tag);if(value!=null)e.textContent=value;if(cls)e.className=cls;return e;};
  let active={},page=1,snapshot=null,lastSuccess=null,loaded=null,requestId=0,controller;
  let csvController,csvRequest=0;
  function message(value){text('history-error',value);$('history-error').hidden=!value;$('history-retry').hidden=!value;$('history-error-details').hidden=true;text('history-error-detail','');}
  function empty(value){const tr=element('tr'),td=element('td',value,'history-empty');td.colSpan=6;tr.append(td);$('history-rows').replaceChildren(tr);}
  function saveUrl(){
    const q=new URLSearchParams(active);q.set('page',page);q.set('size',$('history-size').value);
    if(snapshot!==null)q.set('snapshot',snapshot);
    history.replaceState(null,'',location.pathname+'?'+q);
  }
  function readFields(){
    const result=Object.fromEntries(Object.entries(fields).map(([k,id])=>[k,$(id).value.trim()]));
    if(!result.from||!result.to||result.from>result.to)throw new Error('시작일과 종료일을 모두 입력하고 날짜 순서를 확인하세요.');
    if(result.id&&!/^[1-9][0-9]{0,9}$/.test(result.id)||Number(result.id)>2147483647)throw new Error('회차 번호는 1~2147483647의 정수로 입력하세요.');
    return result;
  }
  function query(){
    const q=new URLSearchParams({from_date:active.from,to_date:active.to,source:active.source,page:String(page),page_size:$('history-size').value});
    if(active.component)q.set('component_type',active.component);
    if(active.id)q.set('passage_id',active.id);
    if(['PENDING','COMPLETED'].includes(active.judgment))q.set('execution_status',active.judgment);
    else if(active.judgment)q.set('final_judgment',active.judgment);
    if(snapshot!==null)q.set('snapshot_max_passage_id',snapshot);
    return q;
  }
  async function safeError(response){
    try{const body=await response.json();if(typeof body?.error?.message==='string')return body.error.message;}catch{}
    return '조회 응답을 확인할 수 없습니다. 서버 연결과 실행 버전을 확인하세요.';
  }
  function render(data){
    const rows=data.items.map(item=>{
      const row=element('tr'),identity=element('td');
      identity.append(element('strong','#'+item.passage_id),element('small',formatTime(item.created_at),'history-time'),element('small',sources[item.source]||'출처: '+item.source,'history-time'));
      row.append(identity,element('td',item.component_type==='MCP3008'?'MCP3008':'Pi 카메라 모듈'));
      const state=item.execution_status==='FAULT'?'FAULT':item.final_judgment||'PENDING',status=element('td');
      status.append(element('span',labels[state]||state,'api-chip '+state));row.append(status);
      const summary=item.defect_codes.map(code=>defects[code]||code);
      if(item.missing_pin_numbers.length)summary.push('누락 핀 '+item.missing_pin_numbers.join(', '));
      row.append(element('td',summary.join(' · ')||(state==='PASS'?'불량 없음':state==='PENDING'?'필수 검사 결과 대기':'품질 판정 확인 필요')));
      const imageRoles=item.images.filter(image=>image.image_url!==null).map(image=>image.camera_role);
      row.append(element('td',imageRoles.length?imageRoles.join(' · ')+' · 상세에서 확인':'이미지 없음','history-muted'));
      const action=element('td'),link=element('a','상세 보기 →','text-link');link.href='/inspections/'+item.passage_id;
      link.setAttribute('aria-label','회차 '+item.passage_id+' 상세 보기');action.append(link);row.append(action);return row;
    });
    if(rows.length)$('history-rows').replaceChildren(...rows);else empty('선택한 기간·조건의 검사 기록이 없습니다.');
    const pages=Math.max(1,Math.ceil(data.total_count/data.page_size));
    text('history-count',data.total_count+'건 · '+(data.source_filter==='VISION_PC'?'실제 검출':data.source_filter==='SIMULATOR'?'시험 기록':'전체 출처')+' · 조회 '+formatTime(data.generated_at));
    text('history-page',page+' / '+pages+' 페이지');
    $('history-prev').disabled=page<=1;$('history-next').disabled=!data.has_next;
  }
  async function load(reset=false){
    if(reset){snapshot=null;page=1;}
    controller?.abort();controller=new AbortController();const own=++requestId;
    loaded=null;message('');$('history-rows').dataset.stale='true';
    if(!lastSuccess)empty('검사 이력 조회 중');
    document.querySelectorAll('#history-form input,#history-form select,#history-form button,#history-size,#history-retry').forEach(el=>el.disabled=true);
    $('history-prev').disabled=true;$('history-next').disabled=true;text('history-page','조회 중');text('history-count','조회 중 · '+sources[active.source]);
    try{
      const response=await fetch('/api/dashboard/history?'+query(),{cache:'no-store',signal:controller.signal});
      if(!response.ok)throw new Error(await safeError(response));
      const body=await response.json();if(own!==requestId)return;
      const data=body.data;snapshot=data.snapshot_max_passage_id;loaded=data;lastSuccess=formatTime(new Date().toISOString());
      saveUrl();render(data);delete $('history-rows').dataset.stale;
    }catch(error){
      if(error.name==='AbortError'||own!==requestId)return;
      empty('검사 기록을 불러오지 못했습니다. 다시 시도해 주세요.');
      delete $('history-rows').dataset.stale;
      message('검사 이력 조회 실패');text('history-error-detail',error.message);$('history-error-details').hidden=false;text('history-count','조회 실패'+(lastSuccess?' · 마지막 성공 '+lastSuccess:''));text('history-page','갱신 중단');
    }finally{if(own===requestId)document.querySelectorAll('#history-form input,#history-form select,#history-form button,#history-size,#history-retry').forEach(el=>el.disabled=false);}
  }
  function search(){try{active=readFields();load(true);}catch(error){message(error.message);}}
  const params=new URLSearchParams(location.search);
  function chooseRange(days){
    const end=today(),start=new Date(end+'T00:00:00Z');start.setUTCDate(start.getUTCDate()-days+1);
    $('history-from').value=start.toISOString().slice(0,10);$('history-to').value=end;
  }
  for(const [key,id] of Object.entries(fields))$(id).value=params.get(key)||((key==='from'||key==='to')?today():key==='source'?'VISION_PC':'');
  if(!params.has('from')&&!params.has('to')&&['today','week'].includes(params.get('period')))chooseRange(params.get('period')==='week'?7:1);
  if(!$('history-source').value)$('history-source').value='VISION_PC';
  $('history-size').value=params.get('size')==='10'?'10':'5';
  const requested=Number(params.get('page'));page=Number.isSafeInteger(requested)&&requested>0&&requested<=2147483647?requested:1;
  if(params.has('snapshot')&&/^\d{1,10}$/.test(params.get('snapshot'))&&Number(params.get('snapshot'))<=2147483647)snapshot=Number(params.get('snapshot'));
  $('history-form').addEventListener('submit',event=>{event.preventDefault();search();});
  document.querySelectorAll('[data-history-days]').forEach(button=>button.addEventListener('click',()=>{chooseRange(Number(button.dataset.historyDays));search();}));
  $('history-retry').addEventListener('click',search);
  $('history-reset').addEventListener('click',()=>{$('history-form').reset();$('history-from').value=today();$('history-to').value=today();search();});
  $('history-size').addEventListener('change',()=>load(true));
  $('history-prev').addEventListener('click',()=>{if(loaded&&page>1){--page;load();}});
  $('history-next').addEventListener('click',()=>{if(loaded?.has_next){++page;load();}});
  $('refresh-button').addEventListener('click',()=>load(true));
  const dialog=$('csv-dialog');
  function csvReady(){
    const valid=$('csv-date').validity.valid&&Boolean($('csv-date').value);
    $('csv-download').disabled=!valid;text('csv-count',valid?'선택한 날짜 전체 · '+sources[$('csv-source').value]:'날짜를 선택하세요.');
  }
  $('history-csv').addEventListener('click',()=>{
    $('csv-date').value=active.from===active.to?active.from:today();$('csv-source').value='VISION_PC';csvReady();dialog.showModal();
  });
  $('csv-date').addEventListener('input',csvReady);$('csv-source').addEventListener('change',csvReady);
  $('csv-cancel').addEventListener('click',()=>dialog.close());
  dialog.addEventListener('close',()=>{++csvRequest;csvController?.abort();$('csv-date').disabled=false;$('csv-source').disabled=false;});
  $('csv-form').addEventListener('submit',async event=>{
    event.preventDefault();if(!$('csv-date').value||!$('csv-date').validity.valid)return;
    csvController?.abort();csvController=new AbortController();const own=++csvRequest;
    const day=$('csv-date').value,source=$('csv-source').value;
    $('csv-download').disabled=true;$('csv-date').disabled=true;$('csv-source').disabled=true;text('csv-count','서버에서 선택일 전체 CSV를 받는 중입니다.');
    try{
      const q=new URLSearchParams({date:day,source});
      const response=await fetch('/api/dashboard/export.csv?'+q,{cache:'no-store',signal:csvController.signal});
      if(!response.ok)throw new Error(await safeError(response));
      if(!response.headers.get('Content-Type')?.startsWith('text/csv'))throw new Error('CSV 응답 형식이 아닙니다.');
      const blob=await response.blob();if(own!==csvRequest)return;
      const url=URL.createObjectURL(blob),link=element('a');link.href=url;link.download='inspection_history_'+day+'_'+source+'.csv';
      document.body.append(link);link.click();link.remove();setTimeout(()=>URL.revokeObjectURL(url),1000);
      text('csv-count','다운로드 요청 완료 · '+day+' · '+sources[source]);
    }catch(error){if(error.name!=='AbortError'&&own===csvRequest)text('csv-count','다운로드 실패 · '+error.message);}
    finally{if(own===csvRequest){$('csv-download').disabled=false;$('csv-date').disabled=false;$('csv-source').disabled=false;}}
  });
  try{active=readFields();load();}catch(error){message(error.message);}
})();
