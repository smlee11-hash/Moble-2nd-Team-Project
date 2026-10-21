"use strict";
(() => {
  const $ = id => document.getElementById(id);
  const labels = {OK:"정상 · OK", NG:"불량 · NG", UNDECIDABLE:"판정불가", PASS:"정상", DEFECT:"불량", HOLD:"보류", PENDING:"검사 대기", COMPLETED:"검사 완료", NOT_REQUIRED:"검사 대상 아님", ERROR:"실행 오류", FAULT:"설비·실행 오류"};
  const roles = {TOP:"상부 · TOP", LEFT:"좌측 · LEFT", RIGHT:"우측 · RIGHT"};
  const components = {MCP3008:"MCP3008", CAMERA_MODULE:"Pi 카메라 모듈", RASPBERRY_PI_CAMERA_MODULE:"Pi 카메라 모듈"};
  const defectLabels = {MCP_PIN_MISSING:"핀 누락", MCP_LABEL_MISSING:"라벨 누락", CAM_LENS_MISSING:"렌즈 누락"};
  const preview = document.body.dataset.mode === 'preview';
  const historyPage = document.body.dataset.history === 'true';
  let generation = 0, controller;
  let selected = document.body.dataset.detailId || new URL(location.href).searchParams.get("passage_id") || "";
  let previewRecords = [], filteredRecords = [], pageNumber = 1;
  let activeFilters = {};
  const time = value => { const date = new Date(value); return value && Number.isFinite(date.getTime()) ? new Intl.DateTimeFormat("ko-KR", {timeZone:"Asia/Seoul",dateStyle:"short",timeStyle:"medium"}).format(date) : "시각 미제공"; };
  const text = (id, value) => {if ($(id)) $(id).textContent = value;};
  function node(tag, value, className) {const element = document.createElement(tag);if(value!=null)element.textContent=value;if(className)element.className=className;return element;}
  async function api(path, signal) {
    const response = await fetch(path, {signal,cache:"no-store",headers:{Accept:"application/json"}});
    let body;
    try {body = await response.json();} catch (_) {throw new Error("웹 서버 응답 형식을 확인해 주세요.");}
    if (!response.ok) {const error = new Error(body.error?.message || "조회 요청을 처리하지 못했습니다.");error.code=body.error?.code;throw error;}
    return body.data;
  }
  function clearRecord(message, style="") {
    if (!$('record-content')) return;
    $('record-content').hidden=true;$('camera-grid').replaceChildren();$('result-rows').replaceChildren();
    $('record-message').hidden=false;$('record-message').className='scope-notice '+style;text('record-message',message);
  }
  function cameraCard(camera) {
    const card=node('section',null,'panel api-camera'),header=node('div',null,'api-camera-header');
    card.dataset.status=camera.status;
    header.append(node('h2',roles[camera.camera_role]),node('span',labels[camera.status] || camera.status,'api-chip '+camera.status));card.append(header);
    const preview=node('div',null,'api-image');
    if(camera.image_proxy_url){
      const image=document.createElement('img');image.alt=roles[camera.camera_role]+' 검사 이미지';
      image.addEventListener('error',()=>{if(preview.isConnected)preview.replaceChildren(node('span','이미지를 불러올 수 없습니다. 파일 준비 상태를 확인해 주세요.'));},{once:true});
      image.src=camera.image_proxy_url;preview.append(image);
    } else {preview.append(node('span',camera.status==='NOT_REQUIRED'?'이 제품에는 해당 측면 검사가 필요하지 않습니다.':'제공된 이미지 없음'));}
    card.append(preview);
    const pins=camera.missing_pin_numbers.join(', ');
    card.append(node('p',pins?'누락 핀: '+pins:'제공된 누락 핀 번호 없음','api-pin'));
    if(camera.reason)card.append(node('p',camera.reason,'api-reason'));
    card.append(node('p',camera.defect_codes.length?camera.defect_codes.join(' · '):'불량 코드 없음','api-code'));
    card.append(node('p',time(camera.inspected_at),'api-hint'));return card;
  }
  function showRecord(data) {
    const raw=data.passage,view=data.display;
    text('record-title','회차 #'+raw.passage_id+' · '+(components[raw.component_type] || raw.component_type));
    text('record-meta','작업 #'+raw.work_order_id+' · '+time(raw.created_at)+' · '+(labels[view.execution_status] || view.execution_status));
    text('raw-judgment',labels[raw.final_judgment] || '최종 판정 대기');
    text('display-judgment',labels[view.final_judgment] || '종합 판정 대기');
    $('raw-judgment').dataset.judgment=raw.final_judgment || 'PENDING';
    $('display-judgment').dataset.judgment=view.final_judgment || 'PENDING';
    const facts=[['회차 번호','#'+raw.passage_id],['작업 번호','#'+raw.work_order_id],['검사 ID',view.inspection_id],['기록 생성 시각',time(raw.created_at)],['데이터 출처',preview?'가상 UI 예시 · DB 미저장':'DB 기록 · 실제/가상 구분 미제공'],['실제 배출 확인','정보 미제공']];
    $('record-facts').replaceChildren(...facts.map(([label,value])=>{const item=node('div');item.append(node('dt',label),node('dd',value));return item;}));
    const cards=[...view.cameras].sort((a,b)=>['TOP','LEFT','RIGHT'].indexOf(a.camera_role)-['TOP','LEFT','RIGHT'].indexOf(b.camera_role));
    $('camera-grid').replaceChildren(...cards.map(cameraCard));
    const rows=raw.results.map(result=>{
      const row=node('tr'),details=result.defects.map(d=>d.defect_type+(d.pin_number!=null?' · 핀 '+d.pin_number:'')+(d.location?' · '+d.location:''));
      for(const value of [result.position+' / #'+result.result_id,result.inspection_item,labels[result.judgment] || result.judgment,details.join(' / ') || '불량 상세 없음',time(result.inspected_at)])row.append(node('td',value));
      return row;
    });
    if(!rows.length){const row=node('tr'),cell=node('td','저장된 개별 검사 결과가 없습니다.');cell.colSpan=5;row.append(cell);rows.push(row);}
    $('result-rows').replaceChildren(...rows);$('record-message').hidden=true;$('record-content').hidden=false;
  }
  async function connection(signal, current) {
    for(const id of ['api','db']){text('connection-'+id,'확인 중');$('connection-'+id).className='api-status';}
    try {
      const data=await api('/api/dashboard/connection',signal);if(current!==generation)return;
      for(const [key,id] of [['api','api'],['database','db']]){
        const state=data[key];text('connection-'+id,state.ok?'연결됨':'확인 필요');$('connection-'+id).className='api-status '+(state.ok?'ok':'error');
        text('connection-'+id+'-note',state.ok?(key==='api'?'서버 실행 응답 확인':'읽기 연결 확인 · 저장 준비와 별개'):state.error.message);
      }
      text('api-state',data.api.ok?'API 서버 연결됨':'API 연결 확인 필요');$('api-dot').style.background=data.api.ok?'#398568':'#c56355';
    } catch(error) {if(error.name==='AbortError'||current!==generation)return;for(const id of ['api','db']){text('connection-'+id,'확인 실패');text('connection-'+id+'-note',error.message);$('connection-'+id).className='api-status error';}text('api-state','연결 확인 실패');}
  }
  async function refresh() {
    const current=++generation;controller?.abort();controller=new AbortController();const signal=controller.signal;
    $('refresh-button').disabled=true;
    if(preview&&historyPage)$('history-csv').disabled=true;
    if(preview&&!historyPage)clearRecord('가상 예시를 불러오고 있습니다.');
    const tasks=preview?[]:[connection(signal,current)];
    if (preview) tasks.push((async()=>{try{
      const data=await api('/preview/data',signal);if(current!==generation)return;
      if(data.source!=='UI_PREVIEW'||data.persisted!==false||!Array.isArray(data.records))throw new Error('가상 예시 형식을 확인해 주세요.');
      previewRecords=data.records;
      if(historyPage){applyFilters(false);$('history-csv').disabled=!previewRecords.length;return;}
      clearRecord('가상 예시를 불러오고 있습니다.');
      const record=previewRecords.find(item=>String(item.passage.passage_id)===selected);
      if(record)showRecord(record);else clearRecord('해당 번호의 가상 예시가 없습니다. 실제 API나 다른 회차로 대체하지 않습니다.','empty');
    }catch(error){if(error.name==='AbortError'||current!==generation)return;if(historyPage){previewRecords=[];$('history-rows').replaceChildren(emptyRow(error.message));text('history-count','가상 예시 조회 실패');filteredRecords=[];renderPagination();}else clearRecord(error.message,'error');}})());
    if(!preview && document.body.dataset.records==='true'){
      clearRecord('검사 기록을 불러오고 있습니다.');
      if(selected && (!/^[1-9][0-9]*$/.test(selected)||Number(selected)>2147483647)){
        clearRecord('회차 번호는 1~2147483647의 정수로 입력하세요.','error');
      } else tasks.push((async()=>{try{
        const data=await api('/api/dashboard/passages/'+(selected||'latest'),signal);if(current!==generation)return;showRecord(data);
      }catch(error){if(error.name==='AbortError'||current!==generation)return;const empty=['NO_INSPECTIONS','PASSAGE_NOT_FOUND'].includes(error.code);clearRecord(error.message,empty?'empty':'error');}})());
    }
    await Promise.allSettled(tasks);if(current===generation){$('refresh-button').disabled=false;text('checked-at','마지막 요청 · '+time(new Date().toISOString()));}
  }
  function emptyRow(message){const row=node('tr'),cell=node('td',message,'history-empty');cell.colSpan=6;row.append(cell);return row;}
  function recordState(record){return record.display.execution_status==='FAULT'?'FAULT':record.display.final_judgment||'PENDING';}
  function localDay(stamp){return new Intl.DateTimeFormat('sv-SE',{timeZone:'Asia/Seoul',year:'numeric',month:'2-digit',day:'2-digit'}).format(new Date(stamp));}
  const filterIds={from:'history-from',to:'history-to',component:'history-component',judgment:'history-judgment',id:'history-id'};
  function storeFilters(){
    const params=new URLSearchParams();for(const [key,value] of Object.entries(activeFilters))if(value)params.set(key,value);
    params.set('page',String(pageNumber));params.set('size',$('history-size').value);
    history.replaceState(null,'',location.pathname+'?'+params.toString());
  }
  function applyFilters(resetPage=true){
    if(!preview||!historyPage)return;
    const values=Object.fromEntries(Object.entries(filterIds).map(([key,id])=>[key,$(id).value.trim()]));
    let message='';if(values.from&&values.to&&values.from>values.to)message='시작일은 종료일보다 늦을 수 없습니다.';
    if(values.id&&(!/^[1-9][0-9]*$/.test(values.id)||Number(values.id)>2147483647))message='회차 번호는 1~2147483647의 정수로 입력하세요.';
    $('history-error').hidden=!message;text('history-error',message);if(message)return;
    activeFilters=values;if(resetPage)pageNumber=1;
    filteredRecords=previewRecords.filter(record=>{
      const day=localDay(record.passage.created_at);
      return (!values.from||day>=values.from)&&(!values.to||day<=values.to)&&(!values.component||record.display.component_type===values.component)&&(!values.judgment||recordState(record)===values.judgment)&&(!values.id||String(record.passage.passage_id)===values.id);
    });renderHistory();
  }
  function renderPagination(){
    const size=Number($('history-size').value),pages=Math.max(1,Math.ceil(filteredRecords.length/size));pageNumber=Math.max(1,Math.min(pageNumber,pages));
    text('history-page',filteredRecords.length?pageNumber+' / '+pages+' 페이지':'검색 결과 없음');$('history-prev').disabled=pageNumber<=1;$('history-next').disabled=pageNumber>=pages;
  }
  function renderHistory(){
    renderPagination();storeFilters();const size=Number($('history-size').value),start=(pageNumber-1)*size;
    const rows=filteredRecords.slice(start,start+size).map(record=>{
      const raw=record.passage,view=record.display,row=node('tr'),identity=node('td');identity.append(node('strong','#'+raw.passage_id),node('small',time(raw.created_at),'history-time'));row.append(identity,node('td',components[raw.component_type]||raw.component_type));
      const state=recordState(record),status=node('td');status.append(node('span',labels[state]||state,'api-chip '+state));row.append(status);
      const defects=[...new Set(view.cameras.flatMap(camera=>camera.defect_codes))];
      const summary=defects.length?defects.map(code=>defectLabels[code]||code).join(' · '):state==='PASS'?'불량 없음':state==='FAULT'?'실행 오류 · 품질 판정 미확정':state==='PENDING'?'필수 검사 결과 대기':'품질 판정 보류';
      row.append(node('td',summary),node('td','미준비','history-muted'));
      const action=node('td'),link=node('a','상세 보기 →','text-link');link.href='/preview/inspections/'+raw.passage_id+location.search;link.setAttribute('aria-label','가상 회차 '+raw.passage_id+' 상세 보기');action.append(link);row.append(action);return row;
    });
    $('history-rows').replaceChildren(...(rows.length?rows:[emptyRow('검색 조건에 맞는 가상 예시가 없습니다. 조건을 바꾸거나 초기화해 주세요.')]));
    text('history-count','검색 결과 '+filteredRecords.length+'건 / 가상 예시 '+previewRecords.length+'건 · 실제 생산 실적 아님');
  }
  function select(value) {
    selected=value;const url=new URL(location.href);if(value)url.searchParams.set('passage_id',value);else url.searchParams.delete('passage_id');history.replaceState(null,'',url);refresh();
  }
  $('lookup-form')?.addEventListener('submit',event=>{event.preventDefault();select($('passage-id').value.trim());});
  $('latest-button')?.addEventListener('click',()=>{$('passage-id').value='';select('');});
  $('detail-lookup-form')?.addEventListener('submit',event=>{event.preventDefault();const value=$('detail-passage-id').value.trim();if(/^[1-9][0-9]*$/.test(value)&&Number(value)<=2147483647)location.assign('/inspections/'+value);});
  if(preview&&historyPage){
    const params=new URLSearchParams(location.search);
    for(const [key,id] of Object.entries(filterIds))$(id).value=params.get(key)||'';
    $('history-size').value=params.get('size')==='10'?'10':'5';const requestedPage=Number(params.get('page'));pageNumber=Number.isSafeInteger(requestedPage)&&requestedPage>0?requestedPage:1;
    $('history-form').addEventListener('submit',event=>{event.preventDefault();applyFilters();});
    $('history-reset').addEventListener('click',()=>{$('history-form').reset();applyFilters();});
    $('history-size').addEventListener('change',()=>{pageNumber=1;renderHistory();});
    $('history-prev').addEventListener('click',()=>{pageNumber--;renderHistory();});$('history-next').addEventListener('click',()=>{pageNumber++;renderHistory();});
    const csvDialog=$('csv-dialog');
    const updateCsvCount=()=>{
      const day=$('csv-date').value;
      const count=day?previewRecords.filter(record=>localDay(record.passage.created_at)===day).length:0;
      text('csv-count',!day?'날짜를 선택하세요.':count?count+'건을 내보냅니다.':'선택한 날짜에 가상 검사 이력이 없습니다.');
      $('csv-download').disabled=!count;
    };
    $('history-csv').addEventListener('click',()=>{
      const from=$('history-from').value,to=$('history-to').value;
      $('csv-date').value=from&&from===to?from:localDay(previewRecords[0].passage.created_at);
      updateCsvCount();csvDialog.showModal();
    });
    $('csv-date').addEventListener('input',updateCsvCount);
    $('csv-cancel').addEventListener('click',()=>csvDialog.close());
    $('csv-form').addEventListener('submit',event=>{
      updateCsvCount();if($('csv-download').disabled)event.preventDefault();
    });
  }
  if(preview&&$('history-back'))$('history-back').href='/preview/inspections'+location.search;
  $('refresh-button').addEventListener('click',refresh);
  const mobileLayout=matchMedia('(max-width: 980px)');
  const setMenu=(open,restoreFocus=true)=>{
    const sidebar=$('sidebar');
    sidebar.inert=mobileLayout.matches&&!open;
    sidebar.classList.toggle('open',open);
    document.body.classList.toggle('menu-open',open);
    $('mobile-scrim').hidden=!open;
    $('menu-button').setAttribute('aria-expanded',String(open));
    if(open)$('menu-close').focus();
    else if(restoreFocus&&mobileLayout.matches)$('menu-button').focus();
  };
  $('menu-button').addEventListener('click',()=>setMenu(!$('sidebar').classList.contains('open')));
  $('menu-close').addEventListener('click',()=>setMenu(false));
  $('mobile-scrim').addEventListener('click',()=>setMenu(false));
  document.addEventListener('keydown',event=>{
    if(!$('sidebar').classList.contains('open'))return;
    if(event.key==='Escape'){event.preventDefault();setMenu(false);return;}
    if(event.key==='Tab'){
      const items=[...$('sidebar').querySelectorAll('a[href],button:not(:disabled)')].filter(item=>item.getClientRects().length);
      const first=items[0],last=items.at(-1);
      if(event.shiftKey&&document.activeElement===first){event.preventDefault();last.focus();}
      else if(!event.shiftKey&&document.activeElement===last){event.preventDefault();first.focus();}
    }
  });
  mobileLayout.addEventListener('change',()=>setMenu(false,false));
  setMenu(false,false);
  if($('passage-id'))$('passage-id').value=selected;
  text('today-label',new Intl.DateTimeFormat('ko-KR',{timeZone:'Asia/Seoul',dateStyle:'long'}).format(new Date()));
  refresh();
})();
