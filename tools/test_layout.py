"""Verify the public JSON settings without compiling or publishing anyone's code."""
from pathlib import Path
from unittest.mock import patch
import json
import publish

actions=[dict(id='setup',name='Linked',connectSetup=True),
         dict(id='panel',name='Panel',connectionAction='setup'),
         dict(id='other',name='Standalone',connectSetup=True),
         dict(id='single',name='Single',singleAction=True)]
assert publish.catalog_actions(actions,False)==['Panel','Standalone']
assert publish.catalog_actions(actions,True)==['Panel','Standalone','Single']

projects={'a':'Audio','b':'Studio','c':'Audio','d':'Tools'}
def sample(folder):
    return {'name':folder, 'category':folder}
def layout(data):
    with patch.object(publish,'plugin',side_effect=sample):
        return publish.catalog_layout(projects,data)

items=layout({'categories':[{'name':'Live','icon':'volume','plugins':['b','a']}],
              'allPlugins':['c','a'],'hiddenPlugins':['d']})
assert [i['category'] for i in items]==['Live','Live','Audio']
assert items[0]['categoryIcon']=='volume' and items[1]['allOrder']==1
assert [i['name'] for i in sorted(items,key=lambda item:item.get('allOrder',512))]==['Audio','Audio','Studio']
assert len(layout({}))==4 and layout({'hiddenPlugins':list(projects)})==[]
for invalid in [{'allPlugins':['missing']},{'allPlugins':['a','a']},{'hiddenPlugins':'a'},
                {'categories':[{'name':'Audio','icon':'https://example.com/icon'}]},
                {'categories':[{'name':'A','plugins':['a']},{'name':'B','plugins':['a']}]},
                {'categories':[{'name':'A'},{'name':'a'}]},{'misspelled':[]}]:
    try:layout(invalid)
    except ValueError:pass
    else:raise AssertionError(invalid)
print('Category order, moves, visibility, allPlugins order and invalid layout checks passed.')
