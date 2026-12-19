/*

File name: bs_swizzle.h

The Swizzler class of the XDK's xgraphics.h, reduced to what the animation uses.
The Xbox build takes the real one; this copy is for the Windows port only.

*/

#ifndef __BS_SWIZZLE_H__
#define __BS_SWIZZLE_H__

#ifdef ANI_WIN32

class Swizzler {
public:
    DWORD m_Width, m_Height, m_Depth;
    DWORD m_MaskU, m_MaskV, m_MaskW;
    DWORD m_u, m_v, m_w;

    void Init(DWORD width, DWORD height, DWORD depth)
    {
        DWORD bit = 1, idx = 1, done;

        m_Width = width; m_Height = height; m_Depth = depth;
        m_MaskU = m_MaskV = m_MaskW = 0;
        m_u = m_v = m_w = 0;

        do
        {
            done = 0;
            if (idx < width)  { m_MaskU |= bit; bit <<= 1; done = bit; }
            if (idx < height) { m_MaskV |= bit; bit <<= 1; done = bit; }
            if (idx < depth)  { m_MaskW |= bit; bit <<= 1; done = bit; }
            idx <<= 1;
        } while (done);
    }

    // Step to the next column or row, wrapping at the edge.
    void IncU() { m_u = (m_u - m_MaskU) & m_MaskU; }
    void IncV() { m_v = (m_v - m_MaskV) & m_MaskV; }
    DWORD Get2D() const { return m_u | m_v; }
};

#endif // ANI_WIN32

#endif // __BS_SWIZZLE_H__
