#pragma once

class CFileUIChatting : public COptionUIChat
{
public:
	CFileUIChatting(void);
	virtual ~CFileUIChatting(void);
	
	virtual	void Write(TiXmlElement* root);		// Write
	virtual	bool Read(TiXmlElement* root);		// Read
	virtual	void InitDefault();					// Initial setup.
};