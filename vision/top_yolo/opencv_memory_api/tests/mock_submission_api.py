import json,re,struct,zlib
from http.server import BaseHTTPRequestHandler,HTTPServer
from email.parser import BytesParser
from email.policy import default
seen={}
class Handler(BaseHTTPRequestHandler):
 def log_message(self,*args):pass
 def do_POST(self):
  try:
   body=self.rfile.read(int(self.headers['Content-Length']))
   assert len(body)<=16*1024*1024
   msg=BytesParser(policy=default).parsebytes(('Content-Type: '+self.headers['Content-Type']+'\r\nMIME-Version: 1.0\r\n\r\n').encode()+body)
   parts={}
   for p in msg.iter_parts():
    name=p.get_param('name',header='content-disposition');assert name not in parts;parts[name]=p
   assert parts['metadata'].get_filename() is None
   meta=parts['metadata'].get_payload(decode=True);assert len(meta)<=32768
   m=json.loads(meta);assert set(m)=={'contract_version','work_order_id','top_model_version','bundle'}
   assert m['contract_version']=='inspection-upload-v1' and m['work_order_id']==7
   b=m['bundle'];assert b['schema_version']==2 and b['process_context'] is None
   for key in ['inspection_id','request_id']:assert re.fullmatch('[0-9a-f]{32}',b[key])
   assert len(b['cameras'])==3 and {c['position'] for c in b['cameras']}=={'TOP','LEFT','RIGHT'}
   fields=set(['metadata'])
   for c in b['cameras']:
    assert set(c)=={'position','status','criteria_version','inspected_at','image_path','reason','defects'}
    assert c['image_path'] is None
    name=c['position'].lower()+'_image'
    if c['status']=='NOT_REQUIRED':
     assert b['component_type']=='CAMERA_MODULE' and c['position']!='TOP'
     assert c['criteria_version'] is None and c['inspected_at'] is None and c['defects']==[] and name not in parts
     continue
    fields.add(name);assert c['status'] in ['PASS','DEFECT','HOLD'] and c['criteria_version'] and c['inspected_at'].endswith('Z')
    if c['status']=='HOLD':assert c['reason'] and c['defects']==[]
    if c['status']=='PASS':assert c['defects']==[]
    if c['status']=='DEFECT':assert c['defects']
    png=parts[name].get_payload(decode=True)
    assert parts[name].get_content_type()=='image/png' and 0<len(png)<=5*1024*1024
    assert png[:8]==b'\x89PNG\r\n\x1a\n'
    pos=8
    while pos<len(png):
     n=struct.unpack('>I',png[pos:pos+4])[0];chunk=png[pos+4:pos+8+n];crc=struct.unpack('>I',png[pos+8+n:pos+12+n])[0]
     assert zlib.crc32(chunk)&0xffffffff==crc
     if chunk[:4]==b'IHDR':
      w,h=struct.unpack('>II',chunk[4:12]);assert w<=8192 and h<=8192 and w*h<=20000000
     pos+=12+n
    assert pos==len(png)
   assert set(parts)==fields
   assert self.headers['Idempotency-Key']==b['request_id']
   status=201;reply={'code':'SAVED','saved':True,'passage_id':123,'inspection_id':b['inspection_id'],'request_id':b['request_id']}
   if self.path=='/flaky':
    if b['request_id'] not in seen:seen[b['request_id']]=body;status=503;reply={}
    else:assert seen[b['request_id']]==body
   elif self.path[1:].isdigit():status=int(self.path[1:]);reply={'code':{409:'SUBMISSION_CONFLICT',422:'WORK_ORDER_NOT_RUNNING'}.get(status,'ERROR')}
   elif self.path=='/validated':status=200;reply={'code':'SUBMISSION_VALIDATED_ONLY','validated':True,'saved':False,'database_checked':False}
   elif self.path=='/already':status=200;reply['code']='ALREADY_SAVED'
   elif self.path=='/bad-id':reply['inspection_id']='bad'
   elif self.path=='/bad-code':reply['code']='unexpected'
   elif self.path=='/wrong-passage':reply['passage_id']=0
   elif self.path=='/plain200':status=200;reply={}
   data=json.dumps(reply).encode();self.send_response(status);self.send_header('Content-Length',str(len(data)));self.end_headers();self.wfile.write(data)
  except Exception as e:
   data=str(e).encode();self.send_response(400);self.send_header('Content-Length',str(len(data)));self.end_headers();self.wfile.write(data);print('CONTRACT ASSERTION',repr(e),flush=True)
HTTPServer(('127.0.0.1',18766),Handler).serve_forever()
