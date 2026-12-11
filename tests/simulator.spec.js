const {test,expect}=require('@playwright/test');
test('keypad chat, navigation and package lifecycle',async({page})=>{
 const errors=[];page.on('pageerror',e=>errors.push(e.message));
 await page.goto('file://'+process.cwd()+'/simulator/index.html');
 await page.locator('#keys button').filter({hasText:/^1$/}).click();
 await page.locator('#join').click();
 await page.locator('#guest input').fill('hello');
 await page.locator('#guest button').click();
 await expect(page.locator('#oled')).toContainText('hello');
 await page.locator('#keys button').filter({hasText:/^D$/}).click();
 await expect(page.locator('#oled')).toContainText('Live Poll');
 await page.locator('#appid').fill('demo');
 for(const body of ['<p>first</p>','<p>second</p>']){
 await page.locator('#package').setInputFiles({name:'demo.nex',mimeType:'text/html',buffer:Buffer.from(body)});
 await page.locator('#install').click();
 await expect(page.locator('#feedback')).toHaveText('Installed locally');
 }
 await page.getByRole('button',{name:'Rollback',exact:true}).click();
 await page.getByRole('button',{name:'demo',exact:true}).click();
 await expect(page.frameLocator('#preview').locator('p')).toHaveText('first');
 // Firmware retains the displaced version as the next rollback target.
 await page.getByRole('button',{name:'Rollback',exact:true}).click();
 await page.getByRole('button',{name:'demo',exact:true}).click();
 await expect(page.frameLocator('#preview').locator('p')).toHaveText('second');
 await page.getByRole('button',{name:'Remove',exact:true}).click();
 await expect(page.getByRole('button',{name:'demo',exact:true})).toHaveCount(0);
 expect(errors).toEqual([]);
});
