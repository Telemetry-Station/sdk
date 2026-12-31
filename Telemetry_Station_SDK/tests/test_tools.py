import copy,hashlib,importlib.util,json,subprocess,sys,tempfile,unittest
import xml.etree.ElementTree as ET
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(ROOT/'tools'))
def module(name):
 s=importlib.util.spec_from_file_location(name,ROOT/'tools'/f'{name}.py');m=importlib.util.module_from_spec(s);s.loader.exec_module(m);return m
build=module('build_f169');production=module('production_record');sample=module('decode_sample')
class Tests(unittest.TestCase):
 def test_bear_connector(self):
  expected = ['VIN_RAW', 'VIN_RAW', 'GND', 'GND', '/Host_Interface/HOST_ENABLE',
              '/Host_Interface/HOST_BOOTED', '/Host_Interface/HOST_TXD',
              '/Host_Interface/HOST_RXD', '/Host_Interface/HOST_TX_ACTIVE',
              'unconnected-(J1-NC-Pad10)']
  with tempfile.TemporaryDirectory() as d:
   path = Path(d)/'board.xml'
   def check(names, omit_peer=None):
    root = ET.Element('export')
    nets = ET.SubElement(root, 'nets')
    for pin, name in enumerate(names, 1):
     net = ET.SubElement(nets, 'net', name=name)
     nc = name.startswith('unconnected-(')
     ET.SubElement(net, 'node', ref='J1', pin=str(pin),
                   pintype='passive+no_connect' if nc else 'passive')
     if not nc and pin != omit_peer:
      ET.SubElement(net, 'node', ref='U1', pin=str(pin))
    ET.ElementTree(root).write(path)
    return subprocess.run([sys.executable, str(ROOT/'tools/check_bear_connector.py'),
                           str(path)], text=True, capture_output=True)
   result = check(expected)
   self.assertEqual(result.returncode, 0, result.stderr)
   self.assertIn('hardware approval are not checked', result.stdout)
   swapped = expected.copy()
   swapped[6], swapped[7] = swapped[7], swapped[6]
   result = check(swapped)
   self.assertEqual(result.returncode, 1)
   self.assertIn('J1.7: expected HOST_TXD, found HOST_RXD', result.stderr)
   result = check(expected[:-1] + ['HOST_SUPPLY_READY'])
   self.assertEqual(result.returncode, 1)
   self.assertIn('J1.10: expected NC, found HOST_SUPPLY_READY', result.stderr)
   result = check(expected, omit_peer=5)
   self.assertEqual(result.returncode, 1)
   self.assertIn('J1.5: expected HOST_ENABLE, found HOST_ENABLE (no connection beyond J1)',
                 result.stderr)
   self.assertEqual(check(expected[:-1]).returncode, 1)
   self.assertEqual(check([]).returncode, 2)
 def test_order(self):
  import json
  o=json.loads((ROOT/'orders/bench.json').read_text());build.validate(o)
  self.assertEqual(o['report_interval_ms'],0)
  repeated=copy.deepcopy(o);repeated['report_interval_ms']=600000;build.validate(repeated)
  for key,value in [('receive_mt',1),('topic_id',12),('schema_id','bad'),('line_capacity',255),('order_id','../x'),('report_interval_ms',-1),('report_interval_ms',True)]:
   bad=copy.deepcopy(o);bad[key]=value
   with self.assertRaises(ValueError):build.validate(bad)
  for bad in [None,[],True]:
   with self.assertRaises(ValueError):build.validate(bad)
  with tempfile.TemporaryDirectory() as d:
   path=Path(d)/'order.json'
   for content in ['{"order_id":"bench","order_id":"other"}','{"topic_id":NaN}']:
    path.write_text(content)
    result=subprocess.run([sys.executable,str(ROOT/'tools/build_f169.py'),'--order',str(path)],
                          text=True,capture_output=True)
    self.assertNotEqual(result.returncode,0)
    self.assertTrue('duplicate JSON key' in result.stderr or 'invalid JSON constant' in result.stderr)
 def test_sample_decoder(self):
  import json
  schema=json.loads((ROOT/'examples/common/generated/schema.json').read_text())
  self.assertEqual(sample.SCHEMA_ID,schema['schemaId'])
  self.assertEqual(schema['exampleHex'],'1234ff85')
  self.assertEqual(sample.decode('1234ff85',True)['temperature_c'],-12.3)
  self.assertEqual(sample.decode('000000d7',True)['temperature_c'],21.5)
  self.assertEqual(sample.decode('1234ff85',True)['sequence'],4660)
  # Fixed vector shared with the generated sample codec; CRC checked against the C SDK.
  self.assertEqual(sample.decode('1234ff852d78')['integrity'],'crc_verified')
  for text,mode in [('1234ff852d79',False),('000000d7',False),('1234ff852d78',True),('zz',True),('',False)]:
   with self.assertRaises(ValueError):sample.decode(text,mode)
 def test_production(self):
  with tempfile.TemporaryDirectory() as d:
   root=Path(d);(root/'measurement').write_text('real evidence fixture');h=hashlib.sha256((root/'measurement').read_bytes()).hexdigest()
   p={'approved_by':'fixture','approval_id':'test','image_sha256':'a'*64,'required_final_state':'off','required_tests':[{'id':'rail','minimum':3.5,'maximum':4.5,'unit':'V'}]}
   r={k:'fixture' for k in ['board_serial','board_revision','station_id','operator','timestamp_utc']};r.update(verified_image_sha256='a'*64,final_state='off',tests=[{'id':'rail','status':'PASS','value':4.0,'unit':'V','evidence':'measurement','evidence_sha256':h}])
   self.assertEqual(production.evaluate(p,r,root)['decision'],'RECORD_ACCEPTED')
   for k,v in [('status','NOT RUN'),('value',4.6),('value',float('nan')),('unit','mV'),('evidence','../missing'),('evidence_sha256','b'*64)]:
    bad=copy.deepcopy(r);bad['tests'][0][k]=v;self.assertEqual(production.evaluate(p,bad,root)['decision'],'HOLD')
   r['tests']=[];self.assertEqual(production.evaluate(p,r,root)['decision'],'HOLD')
 def test_production_invalid_inputs(self):
  with tempfile.TemporaryDirectory() as d:
   root=Path(d)/'evidence-root';root.mkdir();(root/'evidence').write_text('fixture')
   (root.parent/'outside').write_text('fixture')
   digest=hashlib.sha256((root/'evidence').read_bytes()).hexdigest()
   policy={'approved_by':'reviewer','approval_id':'approval','image_sha256':'a'*64,
           'required_final_state':'off','required_tests':[{'id':'rail','minimum':3,'maximum':5,'unit':'V'}]}
   record={k:'fixture' for k in ['board_serial','board_revision','station_id','operator','timestamp_utc']}
   record.update(verified_image_sha256='a'*64,final_state='off',
                 tests=[{'id':'rail','status':'PASS','value':4,'unit':'V','evidence':'evidence','evidence_sha256':digest}])
   self.assertEqual(production.evaluate(policy,record,root)['decision'],'RECORD_ACCEPTED')
   for key,value in [('approved_by',True),('approval_id','  '),('image_sha256',None),
                     ('required_final_state',True),('required_tests',{}),('required_tests',[{}]),
                     ('required_tests',[{'id':''}]),('required_tests',[{'id':' rail'}]),
                     ('required_tests',[{'id':'rail'},{'id':'rail'}]),
                     ('required_tests',[{'id':'rail','minimum':3}]),
                     ('required_tests',[{'id':'rail','minimum':5,'maximum':3,'unit':'V'}]),
                     ('required_tests',[{'id':'rail','minimum':3,'maximum':5,'unit':''}])]:
    bad=copy.deepcopy(policy);bad[key]=value
    with self.subTest(policy_field=key,value=value):
     self.assertEqual(production.evaluate(bad,record,root)['decision'],'HOLD')
   for key,value in [('tests',{}),('tests',[None]),('tests',[{}]),
                     ('tests',[record['tests'][0],record['tests'][0]]),
                     ('board_serial',True),('timestamp_utc',' ')]:
    bad=copy.deepcopy(record);bad[key]=value
    with self.subTest(record_field=key,value=value):
     self.assertEqual(production.evaluate(policy,bad,root)['decision'],'HOLD')
   for key,value in [('value',True),('value',float('inf')),('evidence',None),
                     ('evidence_sha256',None),('evidence',str(root.parent/'outside'))]:
    bad=copy.deepcopy(record);bad['tests'][0][key]=value
    with self.subTest(result_field=key,value=value):
     self.assertEqual(production.evaluate(policy,bad,root)['decision'],'HOLD')
   self.assertEqual(production.evaluate([],record,root)['decision'],'HOLD')
   self.assertEqual(production.evaluate(policy,None,root)['decision'],'HOLD')
   self.assertEqual(production.evaluate(policy,record,root/'missing')['decision'],'HOLD')
   (root/'link').symlink_to(root.parent)
   bad=copy.deepcopy(record);bad['tests'][0]['evidence']='link/outside'
   self.assertEqual(production.evaluate(policy,bad,root)['decision'],'HOLD')
   policy_path=root/'policy.json';record_path=root/'record.json'
   record_path.write_text(json.dumps(record))
   for content in [json.dumps(policy), '{"approved_by":"a","approved_by":"b"}',
                   '{"required_tests":NaN}', '[]', '{']:
    policy_path.write_text(content)
    result=subprocess.run([sys.executable,str(ROOT/'tools/production_record.py'),
                           str(policy_path),str(record_path),'--evidence-root',str(root)],
                          text=True,capture_output=True)
    output=json.loads(result.stdout)
    expected='RECORD_ACCEPTED' if content==json.dumps(policy) else 'HOLD'
    self.assertEqual(output['decision'],expected)
    self.assertEqual(result.returncode,0 if expected=='RECORD_ACCEPTED' else 1)
    self.assertEqual(result.stderr,'')
if __name__=='__main__':unittest.main()
