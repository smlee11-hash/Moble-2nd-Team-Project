"use strict";
(() => {
  const $ = id => document.getElementById(id);
  const labels = {OK:"정상 · OK", NG:"불량 · NG", UNDECIDABLE:"판정불가", PASS:"정상", DEFECT:"불량", HOLD:"보류", PENDING:"검사 대기", COMPLETED:"검사 완료", NOT_REQUIRED:"검사 대상 아님", ERROR:"실행 오류", FAULT:"설비·실행 오류"};
  const roles = {TOP:"상부 · TOP", LEFT:"좌측 · LEFT", RIGHT:"우측 · RIGHT"};
  const components = {MCP3008:"MCP3008", CAMERA_MODULE:"Pi 카메라 모듈", RASPBERRY_PI_CAMERA_MODULE:"Pi 카메라 모듈"};
  let generation = 0, controller;
  let selected = new URL(location.href).searchParams.get("passage_id") || "";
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
    const tasks=[connection(signal,current)];
    if(document.body.dataset.records==='true'){
      clearRecord('검사 기록을 불러오고 있습니다.');
      if(selected && (!/^[1-9][0-9]*$/.test(selected)||Number(selected)>2147483647)){
        clearRecord('회차 번호는 1~2147483647의 정수로 입력하세요.','error');
      } else tasks.push((async()=>{try{
        const data=await api('/api/dashboard/passages/'+(selected||'latest'),signal);if(current!==generation)return;showRecord(data);
      }catch(error){if(error.name==='AbortError'||current!==generation)return;const empty=['NO_INSPECTIONS','PASSAGE_NOT_FOUND'].includes(error.code);clearRecord(error.message,empty?'empty':'error');}})());
    }
    await Promise.allSettled(tasks);if(current===generation){$('refresh-button').disabled=false;text('checked-at','마지막 요청 · '+time(new Date().toISOString()));}
  }
  function select(value) {
    selected=value;const url=new URL(location.href);if(value)url.searchParams.set('passage_id',value);else url.searchParams.delete('passage_id');history.replaceState(null,'',url);refresh();
  }
  $('lookup-form')?.addEventListener('submit',event=>{event.preventDefault();select($('passage-id').value.trim());});
  $('latest-button')?.addEventListener('click',()=>{$('passage-id').value='';select('');});
  $('refresh-button').addEventListener('click',refresh);
  const setMenu=open=>{$('sidebar').classList.toggle('open',open);$('mobile-scrim').hidden=!open;$('menu-button').setAttribute('aria-expanded',String(open));};
  $('menu-button').addEventListener('click',()=>setMenu(!$('sidebar').classList.contains('open')));$('mobile-scrim').addEventListener('click',()=>setMenu(false));
  if($('passage-id'))$('passage-id').value=selected;
  text('today-label',new Intl.DateTimeFormat('ko-KR',{timeZone:'Asia/Seoul',dateStyle:'long'}).format(new Date()));
  refresh();
})();
