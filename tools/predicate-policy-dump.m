// SPDX-License-Identifier: BSD-2-Clause
// On a Mac: the tables of NSPredicate's security policy as XML, for tools/gen-predicate-policy.py.
#import <Foundation/Foundation.h>
extern void *_CFPredicatePolicyData(void); extern id _CFPredicatePolicyRestrictedClasses(void); extern id _CFPredicatePolicyRestrictedSelectors(void);
int main(){@autoreleasepool{ void **d=_CFPredicatePolicyData(); NSMutableArray *a=[NSMutableArray array]; for(int i=0;i<7;i++)[a addObject:(id)d[i]];
 NSData *x=[NSPropertyListSerialization dataWithPropertyList:@{@"data":a,@"classes":_CFPredicatePolicyRestrictedClasses(),@"selectors":_CFPredicatePolicyRestrictedSelectors()} format:NSPropertyListXMLFormat_v1_0 options:0 error:0];
 fwrite(x.bytes,1,x.length,stdout); }}
